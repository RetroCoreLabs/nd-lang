#!/usr/bin/env bash
# gate.sh - the tutorial programs as .snx modules (docs/snx-format.md): the gate snx_tutorial.
#
#   tests/snx/gate.sh PLANC WORK_DIR [nd|ieee]
#
# The third word is how REAL is computed (tools/snx/build-snx.sh, SNX_REAL): "nd" (the
# default here: the ND-500's own arithmetic, the one NAME.out can be compared with - the
# gate snx_tutorial) or "ieee" (the PC's, the default of a .snx program - the gate
# snx_tutorial_ieee).
#
# For every program of tests/tutorial/MANIFEST that has a NAME.out (what the real PLANC-500 G
# program printed): build it with tools/snx/build-snx.sh, run it under the stand-in host
# tools/snx/run-snx.cjs, and compare what it printed with NAME.out by the rule of the host
# gate (tests/host/e2e_host.c, "HOW THE TEXTS ARE COMPARED"): every carriage return taken out
# and one line feed added at the end - the line end the emulator shell printed after the
# program. Nothing else is changed.
#
# Programs that do not pass yet are named in tests/snx/SNX-OPEN, each with its BUGS.md entry.
# A program on that list that passes fails the gate until its line is taken out; a program
# that fails and is not on it fails the gate. With "ieee" the list tests/snx/SNX-OPEN-IEEE
# is read as well: the programs whose REAL output is the PC's and not the ND-500's.
#
# Needs WASI_SDK (the wasi-sdk folder) and node. Without them: NOT RUN, exit 77.
# Exit 0 all passed or open as listed, 1 a failure, 2 a usage mistake.
set -uo pipefail

if [ $# -lt 2 ] || [ $# -gt 3 ]; then
    echo "usage: $0 PLANC WORK_DIR [nd|ieee]" >&2
    exit 2
fi
planc=$1
work=$2
real=${3:-nd}
case "$real" in
nd | ieee) ;;
*)
    echo "usage: $0 PLANC WORK_DIR [nd|ieee]" >&2
    exit 2
    ;;
esac
export SNX_REAL=$real
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
tut="$repo/tests/tutorial"
open_lists=("$here/SNX-OPEN")
if [ "$real" = ieee ]; then
    open_lists+=("$here/SNX-OPEN-IEEE")
fi

if [ -z "${WASI_SDK:-}" ] || [ ! -x "$WASI_SDK/bin/clang" ]; then
    echo "NOT RUN: WASI_SDK does not name a wasi-sdk folder (with bin/clang)"
    exit 77
fi
if ! command -v node >/dev/null 2>&1; then
    echo "NOT RUN: node is not on the PATH"
    exit 77
fi
mkdir -p "$work"
# the runtime's objects are compiled once for all the programs (tools/snx/build-snx.sh)
export SNX_OBJ_DIR="$work/runtime"
# the compiler version for the snx.name section, worked out once: "git describe --dirty"
# looks at the whole working tree, which takes minutes on a Windows drive under WSL
SNX_COMPILER="nd-lang planc $(git -C "$(dirname "$0")" describe --always --dirty 2>/dev/null || echo unknown)"
export SNX_COMPILER

# The open list: "PATH BUGS.md Wn: cause". Comment lines start with #.
declare -A open_cause
bad=0
for open_list in "${open_lists[@]}"; do
    while IFS= read -r line; do
        case "$line" in '#'* | '') continue ;; esac
        name=${line%% *}
        cause=${line#* }
        case "$cause" in
        'BUGS.md '*) ;;
        *)
            echo "FAILED  $name: its line in $(basename "$open_list") cites no BUGS.md entry"
            bad=1
            ;;
        esac
        if [ -n "${open_cause[$name]:-}" ]; then
            echo "FAILED  $name: named twice in the open lists"
            bad=1
        fi
        open_cause[$name]=$cause
    done <"$open_list"
done

# The tutorial programs whose whole point is to show a warning of the real compiler, with the
# number of warnings PLANC-500 G gave for each (the *** WARNING lines of NAME.diag, its recorded
# output). build-snx.sh needs exactly this count (SNX_EXPECT_WARNINGS); a changed count fails.
# Every other program builds with 0 warnings. Each count is checked against the .diag below.
declare -A expect_warnings=(
    [ch02/T0204]=1
    [ch02/T0211]=1
    [ch03/T0309]=2
    [ch05/T0506]=1
    [ch09/T0910]=1
)

passed=0
opened=0
failed=0
declare -A seen
while read -r path rest; do
    case "$path" in '#'* | '') continue ;; esac
    [ -f "$tut/$path.out" ] || continue
    seen[$path]=1
    name=$(basename "$path")
    date_env=()
    case " $rest " in
    *' date='*)
        d=${rest#*date=}
        date_env=(env "SOURCE_DATE_EPOCH=${d%% *}")
        ;;
    esac
    ok=0
    # The exact warning count of the programs that keep the real compiler's warning on purpose
    # (expect_warnings above); every other program must build with 0 (build-snx.sh).
    exp=${expect_warnings[$path]:-0}
    if [ "$exp" -ne 0 ]; then
        real_count=$(grep -c '\*\*\* WARNING' "$tut/$path.diag" 2>/dev/null || true)
        if [ "${real_count:-0}" -ne "$exp" ]; then
            echo "FAILED  $path: expected $exp warnings here, the real compiler's .diag has ${real_count:-0}"
            failed=$((failed + 1))
            continue
        fi
    fi
    if SNX_EXPECT_WARNINGS=$exp "${date_env[@]}" bash "$repo/tools/snx/build-snx.sh" "$planc" "$tut/$path.PLNC" \
        "$work/$name.wasm" -I "$tut/$(dirname "$path")" -I "$repo/tests/oracle/be" \
        >"$work/$name.build.log" 2>&1; then
        timeout 60 node "$repo/tools/snx/run-snx.cjs" "$work/$name.wasm" \
            2>"$work/$name.err" | tr -d '\r' >"$work/$name.got"
        echo >>"$work/$name.got"
        if cmp -s "$work/$name.got" "$tut/$path.out"; then
            ok=1
        fi
    else
        echo "build failed" >"$work/$name.err"
    fi
    if [ -n "${open_cause[$path]:-}" ]; then
        if [ $ok -eq 1 ]; then
            echo "FAILED  $path: it is on an open list (tests/snx) and it passes now - take its line out"
            failed=$((failed + 1))
        else
            opened=$((opened + 1))
        fi
    elif [ $ok -eq 1 ]; then
        passed=$((passed + 1))
    else
        echo "FAILED  $path: it prints something else than the real compiler's program"
        head -c 300 "$work/$name.err"
        diff "$work/$name.got" "$tut/$path.out" | head -6
        failed=$((failed + 1))
    fi
done <"$tut/MANIFEST"

for name in "${!open_cause[@]}"; do
    if [ -z "${seen[$name]:-}" ]; then
        echo "FAILED  a line of the open lists names no program of the MANIFEST with a .out: $name"
        bad=1
    fi
done

echo "snx_tutorial ($real REAL): $passed passed, $opened open (named in the open lists), $failed failed"
if [ $failed -ne 0 ] || [ $bad -ne 0 ]; then
    exit 1
fi
exit 0
