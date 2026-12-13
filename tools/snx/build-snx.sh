#!/usr/bin/env bash
# build-snx.sh - builds a PLANC program as a .snx module (docs/snx-format.md):
#   planc --emit c  ->  clang --target=wasm32-wasi (wasi-sdk) with libplanc's .snx sources
#   ->  one WebAssembly module that imports only the door snx.mon_call and exports its
#   memory as "memory" and its start as _start.
#
#   tools/snx/build-snx.sh PLANC SOURCE.PLNC OUT.wasm [planc options...]
#
#   PLANC     the planc command (the build's planc_driver)
#   WASI_SDK  (environment) the folder of wasi-sdk 25; required
#   SNX_EXPECT_WARNINGS  (environment, optional) for test programs only: the exact number of
#             warnings the main source gives (the rule is written at planc_in below)
#   SNX_REAL  (environment, optional) how REAL is computed: "ieee" (the default for .snx,
#             owner 2026-12-04) - the PC's floating point, -DPLANC_REAL_IEEE - or "nd" - the
#             ND-500's own, bit for bit as on the machine (src/planc/runtime/planc_real.c)
#
# libplanc for a .snx program: every runtime source except planc_mon_ndmon.c (ndmonlib in
# the same process; its place is taken by planc_mon_snx.c), planc_term.c (sockets) and
# planc_monx.c (XMSG, on hold). Built with -DPLANC_SNX. Linked with --no-entry: the module
# has no C start code, sintranx calls the export _start (planc_snx_main).
set -euo pipefail

if [ $# -lt 3 ]; then
    echo "usage: $0 PLANC SOURCE.PLNC OUT.wasm [planc options...]" >&2
    exit 2
fi
planc=$1
src=$2
out=$3
shift 3
if [ -z "${WASI_SDK:-}" ] || [ ! -x "$WASI_SDK/bin/clang" ]; then
    echo "build-snx.sh: WASI_SDK must name the wasi-sdk folder (with bin/clang)" >&2
    exit 77
fi

real=${SNX_REAL:-ieee}
case "$real" in
ieee) real_flag=-DPLANC_REAL_IEEE ;;
nd) real_flag=-DPLANC_REAL_ND ;;
*)
    echo "build-snx.sh: SNX_REAL must be ieee or nd, not $real" >&2
    exit 2
    ;;
esac

# SNX_DEBUG=1 (environment, optional): a module to step in a debugger. planc -g writes the
# PLANC line of each statement (#line), clang builds with -g -O0, and the DWARF sections
# (.debug_*) stay in the module (debug information is DWARF, owner 2026-12-04). The paths in
# them are short: the PLANC source as its file name alone (planc runs in the source's folder),
# the runtime as runtime/, the generated C as prog.c. The default (no SNX_DEBUG) is -O2
# without -g, unchanged.
case "${SNX_DEBUG:-0}" in
1)
    opt="-g -O0"
    mode=g
    ;;
0)
    opt=-O2
    mode=o
    ;;
*)
    echo "build-snx.sh: SNX_DEBUG must be 0 or 1, not $SNX_DEBUG" >&2
    exit 2
    ;;
esac

here=$(cd "$(dirname "$0")" && pwd)
runtime=$(cd "$here/../../src/planc/runtime" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
maps="-fdebug-compilation-dir=. -ffile-prefix-map=$runtime=runtime -ffile-prefix-map=$work/= -ffile-prefix-map=$WASI_SDK=wasi-sdk"

# THE RULE FOR PLANC'S MESSAGES (owner 2026-12-11): the build decides on planc's COUNTS of errors
# and warnings (planc --counts, the line "planc-counts errors=E warnings=W"; src/planc/driver/planc.c),
# never on the text it prints.
#   - Every build needs 0 errors and 0 warnings. planc exits 0 after a warning (the real compilers
#     go on after a warning too), so a build that looked only at the exit code shipped a program
#     whose source the real PLANC-500 G and PLANC-100 F both warn about (ndchat CHAT.PLNC, a local
#     named SHIFT, 2026-12-11).
#   - SNX_EXPECT_WARNINGS=N (environment, optional): the main source must give EXACTLY N warnings,
#     no more and no fewer; a changed count fails the build. It is ONLY for test programs whose
#     whole point is to show the real compiler's warning (tests/snx/gate.sh, the tutorial programs
#     with a WARNING in their .diag; N is the count of the real compiler's .diag). No other caller
#     - a chat build, a tool - may set it. It never covers the SNX_WITH sources or the libraries
#     built here: they need 0.
#   - Errors are never expected: errors > 0, or a non-zero exit, always stops the build.
expect_warnings=${SNX_EXPECT_WARNINGS:-0}
case "$expect_warnings" in
'' | *[!0-9]*)
    echo "build-snx.sh: SNX_EXPECT_WARNINGS must be a number, not $expect_warnings" >&2
    exit 2
    ;;
esac

# planc_in DIR EXPECTED planc-arguments...: runs planc --counts in DIR and stops the build unless
# it exits 0 with 0 errors and EXPECTED warnings. planc's messages go to stderr as they are.
planc_in() {
    local dir=$1
    local expected=$2
    shift 2
    local counts="$work/planc-counts"
    local status=0
    (cd "$dir" && "$@" --counts) >"$counts" || status=$?
    local line errors warnings
    line=$(grep -E '^planc-counts errors=[0-9]+ warnings=[0-9]+$' "$counts" || true)
    if [ -z "$line" ]; then
        echo "build-snx.sh: planc gave no count line (exit $status); no module is built" >&2
        exit 1
    fi
    errors=${line#planc-counts errors=}
    errors=${errors%% *}
    warnings=${line##*warnings=}
    if [ "$status" -ne 0 ] || [ "$errors" -ne 0 ]; then
        echo "build-snx.sh: planc: $errors errors (exit $status); no module is built" >&2
        exit 1
    fi
    if [ "$warnings" -ne "$expected" ]; then
        echo "build-snx.sh: planc: $warnings warnings, $expected expected; no module is built" >&2
        exit 1
    fi
}

if [ "$mode" = g ]; then
    planc_abs=$(cd "$(dirname "$planc")" && pwd)/$(basename "$planc")
    planc_in "$(dirname "$src")" "$expect_warnings" "$planc_abs" --emit c -g "$@" "$(basename "$src")" -o "$work/prog.c"
else
    planc_in . "$expect_warnings" "$planc" --emit c "$@" "$src" -o "$work/prog.c"
fi

# SNX_WITH (environment, optional): the other PLANC sources of the program, separated by blanks -
# modules compiled on their own and linked with the main one, as a .MODE file LOADs them (the chat
# client is CHAT with CHATARR and CHATLIB). Each is compiled with the same planc options and
# --no-main: the program starts at the main source's PROGRAM, as the ND linkers start at the
# first unit loaded (CHATVT loads the server CHATSV, a program too).
with_objects=()
k=0
for w in ${SNX_WITH:-}; do
    k=$((k + 1))
    if [ "$mode" = g ]; then
        planc_in "$(dirname "$w")" 0 "$planc_abs" --emit c --no-main -g "$@" "$(basename "$w")" -o "$work/with$k.c"
    else
        planc_in . 0 "$planc" --emit c --no-main "$@" "$w" -o "$work/with$k.c"
    fi
    with_objects+=("$work/with$k.o")
done

# The PLANC-SCREEN-H routines (src/planc/runtime/screen-planc/SCREEN.PLNC, copied from the real INTERF) only
# when the program calls one of the routines it exports; built like VTLIB below, and before it, so the
# VT routines SCREEN.PLNC calls bring VTLIB in too.
screen_names='planc_p_(BLANKSCREEN|RESETSCREEN|BYTDIS|FRAME|FULLBAR|INTDIS)\b'
if grep -qE "$screen_names" "$work/prog.c" "$work"/with*.c 2>/dev/null; then
    k=$((k + 1))
    planc_in . 0 "$planc" --emit c --no-main -I "$runtime/screen-planc/snx" "$@" "$runtime/screen-planc/SCREEN.PLNC" \
        -o "$work/with$k.c"
    with_objects+=("$work/with$k.o")
fi

# The screen library (src/planc/runtime/screen-planc/VTLIB.PLNC, the VTM routines in PLANC) only when the
# program calls one of the routines it exports, built with the .snx settings
# (src/planc/runtime/screen-planc/snx/*.DEFS, the ND-500's values) ahead of the program's own -I folders, and
# --no-main like an SNX_WITH source.
vtlib_names='planc_p_VT(INIT|PCUR|CEOL|CBOL|CLIN|CSCR|WRIT|WBUF|CREC|DSCR|INBT)\b'
if grep -qE "$vtlib_names" "$work/prog.c" "$work"/with*.c 2>/dev/null; then
    k=$((k + 1))
    planc_in . 0 "$planc" --emit c --no-main -I "$runtime/screen-planc/snx" "$@" "$runtime/screen-planc/VTLIB.PLNC" \
        -o "$work/with$k.c"
    with_objects+=("$work/with$k.o")
fi

sources="planc_arith planc_core planc_filelib planc_fmt planc_io planc_lib planc_monlib
         planc_monp planc_mon_snx planc_real planc_real_in planc_real_out"
# The XMP routines (src/planc/runtime/xmp_snx.c: the real XMP-500-B02's monitor calls through the door)
# only when the program calls one, so a program without XMSG is the same module as before.
if grep -q 'planc_p_XMP' "$work/prog.c" "$work"/with*.c 2>/dev/null; then
    sources="$sources xmp_snx"
fi
# SNX_OBJ_DIR (environment, optional): a folder that keeps the runtime's objects between
# builds (one folder for each choice of REAL and of SNX_DEBUG); one is compiled again when its source or a
# runtime header is newer.
objdir=${SNX_OBJ_DIR:-$work}/$real-$mode
mkdir -p "$objdir"
newest_header=$(ls -t "$runtime"/*.h "$runtime"/*.inc | head -1)
objects=()
for s in $sources; do
    o="$objdir/$s.o"
    if [ ! -f "$o" ] || [ "$runtime/$s.c" -nt "$o" ] || [ "$newest_header" -nt "$o" ]; then
        "$WASI_SDK/bin/clang" --target=wasm32-wasi --sysroot="$WASI_SDK/share/wasi-sysroot" \
            $opt $maps -DPLANC_SNX $real_flag -I"$runtime" -c "$runtime/$s.c" -o "$o.tmp.$$"
        mv "$o.tmp.$$" "$o"
    fi
    objects+=("$o")
done
"$WASI_SDK/bin/clang" --target=wasm32-wasi --sysroot="$WASI_SDK/share/wasi-sysroot" \
    $opt $maps -DPLANC_SNX $real_flag -I"$runtime" -c "$work/prog.c" -o "$work/prog.o"
for o in "${with_objects[@]}"; do
    "$WASI_SDK/bin/clang" --target=wasm32-wasi --sysroot="$WASI_SDK/share/wasi-sysroot" \
        $opt $maps -DPLANC_SNX $real_flag -I"$runtime" -c "${o%.o}.c" -o "$o"
done
"$WASI_SDK/bin/clang" --target=wasm32-wasi --sysroot="$WASI_SDK/share/wasi-sysroot" \
    -nostartfiles -Wl,--no-entry -o "$out" "$work/prog.o" "${with_objects[@]}" "${objects[@]}"
# The sintranx sections snx.version and snx.name, right after the header (owner 2026-12-04).
# The compiler version is the nd-lang commit the build came from ("-dirty" with local changes).
# A caller that builds many programs sets SNX_COMPILER once (tests/snx/gate.sh does).
here=$(cd "$(dirname "$0")" && pwd)
if [ -z "${SNX_COMPILER:-}" ]; then
    SNX_COMPILER="nd-lang planc $(git -C "$here" describe --always --dirty 2>/dev/null || echo unknown)"
fi
program=$(basename "$src")
program=${program%.*}
python3 "$here/add-snx-sections.py" "$out" "$program" PLANC "$SNX_COMPILER"
