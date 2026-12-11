#!/usr/bin/env bash
# counts-test.sh - the error and warning counts of planc and the rule build-snx.sh keeps on them
# (docs/how-it-builds.md, "Error and warning counts").
#
#   tests/snx/counts-test.sh driver PLANC WORK_DIR    the gate driver_counts: planc --counts
#   tests/snx/counts-test.sh snx PLANC WORK_DIR       the gate snx_counts: tools/snx/build-snx.sh
#
# driver: planc --counts prints "planc-counts errors=E warnings=W" on standard output for a clean
# source (0 0, exit 0), a source with one warning (0 1, exit 0), one with two warnings (0 2) and
# one with an error (E > 0, exit 1); without --counts standard output stays empty.
# snx: build-snx.sh builds the clean source; fails on the one-warning source with no expected
# count; builds it with SNX_EXPECT_WARNINGS=1; fails it with SNX_EXPECT_WARNINGS=2 and with =0; and
# fails the error source even with an expected count. Needs WASI_SDK; without it NOT RUN, exit 77.
#
# The sources are written here. The one-warning source is tests/tutorial/ch02/T0204.PLNC: the real
# PLANC-500 G gave it one warning (its .diag, IDENTIFIER ALREADY SPECIFIED/DECLARED - names longer
# than 10 letters are cut to the same 10).
# Exit 0 all passed, 1 a failure, 2 a usage mistake, 77 NOT RUN.
set -uo pipefail

if [ $# -ne 3 ]; then
    echo "usage: $0 driver|snx PLANC WORK_DIR" >&2
    exit 2
fi
mode=$1
planc=$2
work=$3
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
mkdir -p "$work"
failed=0

fail() {
    echo "FAILED  $*"
    failed=1
}

# clean: T0204 with names that differ within 10 letters
cat >"$work/CLEAN.PLNC" <<'EOF'
MODULE clean
INTEGER ARRAY : stack(0:300)
INTEGER : tin, tout
PROGRAM : main
  INISTACK stack
  20 =: tin
  -5 =: tout
  OUTPUT(1,'I4',tin)
ENDROUTINE
ENDMODULE
EOF
cp "$repo/tests/tutorial/ch02/T0204.PLNC" "$work/WARN1.PLNC"
# two warnings: two pairs of names cut to the same 10 letters
cat >"$work/WARN2.PLNC" <<'EOF'
MODULE warn2
INTEGER ARRAY : stack(0:300)
INTEGER : temperature_inside, temperature_outside
INTEGER : pressure_ab_inside, pressure_ab_outside
PROGRAM : main
  INISTACK stack
  20 =: temperature_inside
  OUTPUT(1,'I4',temperature_inside)
ENDROUTINE
ENDMODULE
EOF
# an error: a name that is not declared
cat >"$work/ERR.PLNC" <<'EOF'
MODULE err
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  20 =: nowhere
ENDROUTINE
ENDMODULE
EOF

case "$mode" in
driver)
    # check NAME EXIT ERRORS WARNINGS: planc --counts on NAME.PLNC
    check() {
        local name=$1 want_exit=$2 want_e=$3 want_w=$4 got_exit=0
        "$planc" --counts "$work/$name.PLNC" -o "$work/$name.s" >"$work/$name.counts" 2>"$work/$name.err" ||
            got_exit=$?
        local got
        got=$(cat "$work/$name.counts")
        if [ "$got_exit" -ne "$want_exit" ]; then
            fail "$name: exit $got_exit, $want_exit expected"
        fi
        if [ "$want_e" = any ]; then
            case "$got" in
            'planc-counts errors=0 '* | '') fail "$name: \"$got\", errors > 0 expected" ;;
            'planc-counts errors='[0-9]*" warnings=$want_w") ;;
            *) fail "$name: \"$got\", errors > 0 and warnings=$want_w expected" ;;
            esac
        elif [ "$got" != "planc-counts errors=$want_e warnings=$want_w" ]; then
            fail "$name: \"$got\", \"planc-counts errors=$want_e warnings=$want_w\" expected"
        fi
    }
    check CLEAN 0 0 0
    check WARN1 0 0 1
    check WARN2 0 0 2
    check ERR 1 any 0
    # without --counts nothing on standard output
    "$planc" "$work/WARN1.PLNC" -o "$work/plain.s" >"$work/plain.out" 2>/dev/null
    if [ -s "$work/plain.out" ]; then
        fail "without --counts planc wrote to standard output"
    fi
    ;;
snx)
    if [ -z "${WASI_SDK:-}" ] || [ ! -x "$WASI_SDK/bin/clang" ]; then
        echo "NOT RUN: WASI_SDK does not name a wasi-sdk folder (with bin/clang)"
        exit 77
    fi
    export SNX_OBJ_DIR="$work/runtime"
    export SNX_COMPILER="nd-lang planc counts-test"
    # build WANT NAME [EXPECTED]: build-snx.sh on NAME.PLNC, with SNX_EXPECT_WARNINGS=EXPECTED
    # when given; WANT is ok or fail
    build() {
        local want=$1 name=$2 got=ok
        local envs=(env -u SNX_EXPECT_WARNINGS)
        if [ $# -ge 3 ]; then
            envs=(env "SNX_EXPECT_WARNINGS=$3")
        fi
        rm -f "$work/$name.wasm"
        "${envs[@]}" bash "$repo/tools/snx/build-snx.sh" "$planc" "$work/$name.PLNC" "$work/$name.wasm" \
            >"$work/$name.${3:-none}.log" 2>&1 || got=fail
        if [ "$got" = ok ] && [ ! -s "$work/$name.wasm" ]; then
            got=fail
        fi
        if [ "$got" != "$want" ]; then
            fail "build-snx.sh $name (expected warnings ${3:-not set}): $got, $want expected"
            sed 's/^/        /' "$work/$name.${3:-none}.log"
        fi
    }
    build ok CLEAN
    build fail WARN1
    build ok WARN1 1
    build fail WARN1 2
    build fail WARN1 0
    build ok WARN2 2
    build fail WARN2 1
    build fail ERR
    build fail ERR 0
    build fail CLEAN 1
    ;;
*)
    echo "usage: $0 driver|snx PLANC WORK_DIR" >&2
    exit 2
    ;;
esac

if [ $failed -eq 0 ]; then
    echo "counts-test $mode: all passed"
fi
exit $failed
