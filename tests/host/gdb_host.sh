#!/bin/sh
# A PLANC program debugged on the PC with gdb (docs/TODO.md A8, PLAN.md H7).
#
#   gdb_host.sh PLANC_RUN GDB WORK PORT
#
# planc-run --on host --debug PORT builds tests/tutorial/ch10/T1002.PLNC with planc -g
# (the #line lines and the DATA / LOCALS views of src/planc/be-c/emit_c.c) and cc -g -O0, and
# starts it under gdbserver on localhost:PORT. gdb in batch mode connects, puts a
# breakpoint on PLANC line 14 (the body of ROUTINE plus: "@ + k RETURN"), and when it stops
# shows the call chain and two values:
#   - K, the parameter of plus: line 24 calls "10 plus(4) show", and the program prints 14
#     there, so K is 4;
#   - N, the module's data-element: line 22 sets it to 8 ("2 + 3 twice =: n"), and the
#     program prints that 8 as its third number.
# Then the breakpoint is deleted, the program runs to its end, and what it printed must be
# tests/tutorial/ch10/T1002.out, the output of the real PLANC-500 program.
# Exit 0: all held; 1: a check failed (the reason on stderr).

RUN=$1
GDB=$2
WORK=$3
PORT=$4
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$HERE/../tutorial/ch10/T1002.PLNC
OUT=$HERE/../tutorial/ch10/T1002.out

fail() {
    echo "gdb_host: $*" >&2
    exit 1
}

rm -rf "$WORK"
mkdir -p "$WORK" || fail "cannot make $WORK"

"$RUN" --on host --debug "$PORT" --work "$WORK" "$SRC" >"$WORK/run.out" 2>"$WORK/run.err" </dev/null &
RUN_PID=$!

# gdbserver says "Listening on port PORT" when it listens; at most 30 s
i=0
while ! grep -q "Listening on port $PORT" "$WORK/run.err" 2>/dev/null; do
    i=$((i + 1))
    if [ $i -gt 300 ] || ! kill -0 $RUN_PID 2>/dev/null; then
        cat "$WORK/run.err" >&2
        kill $RUN_PID 2>/dev/null
        fail "gdbserver did not listen on port $PORT"
    fi
    sleep 0.1
done

# -iex add-auto-load-safe-path: gdb runs a script a program carries (.debug_gdb_scripts) only
# from a folder it trusts. The program built here carries the pretty-printer of planc_rt.h,
# which shows the DATA / LOCALS members as numbers where the compiler has no big-endian
# struct (clang); under GCC it is not in the program and the line changes nothing.
"$GDB" -batch -nx \
    -iex "add-auto-load-safe-path $WORK" \
    -ex "file $WORK/T1002" \
    -ex "target remote localhost:$PORT" \
    -ex "break T1002.PLNC:14" \
    -ex "continue" \
    -ex "bt" \
    -ex "print LOCALS->K" \
    -ex "print DATA->N" \
    -ex "delete" \
    -ex "continue" \
    </dev/null >"$WORK/gdb.out" 2>&1
GDB_RC=$?
wait $RUN_PID
RUN_RC=$?

show() {
    echo "---- gdb ----" >&2
    cat "$WORK/gdb.out" >&2
    echo "---- planc-run stderr ----" >&2
    cat "$WORK/run.err" >&2
}

[ $GDB_RC -eq 0 ] || { show; fail "gdb ended with $GDB_RC"; }
[ $RUN_RC -eq 0 ] || { show; fail "planc-run ended with $RUN_RC"; }
# the stop: in ROUTINE plus, on PLANC line 14
grep -q "^Breakpoint 1, p0_PLUS (.*T1002.PLNC:14$" "$WORK/gdb.out" || { show; fail "no stop on T1002.PLNC:14"; }
# the call chain: plus, called from the main program on line 24
grep -q "^#0  p0_PLUS (.*T1002.PLNC:14$" "$WORK/gdb.out" || { show; fail "frame 0 is not plus at line 14"; }
grep -q "^#1  .* in p0_MAIN (.*T1002.PLNC:24$" "$WORK/gdb.out" || { show; fail "frame 1 is not the main program at line 24"; }
# the two values (the first two value prints of the session are $1 and $2)
grep -q '^\$1 = 4$' "$WORK/gdb.out" || { show; fail "K is not 4"; }
grep -q '^\$2 = 8$' "$WORK/gdb.out" || { show; fail "N is not 8"; }
# the program ran to its end and printed what the real program printed (carriage returns
# out, the line ends at the end out: the comparison of tests/host/e2e_host.c)
got=$(tr -d '\r' <"$WORK/run.out" | grep -v '^Process \|^Listening on\|^Remote debugging\|^Child exited\|^Detaching')
want=$(tr -d '\r' <"$OUT")
[ "$got" = "$want" ] || { show; echo "got:  [$got]" >&2; echo "want: [$want]" >&2; fail "the program printed something else"; }
echo "gdb_host: stop on T1002.PLNC:14, plus called from line 24, K = 4, N = 8, output equal"
exit 0
