#!/bin/bash
# A jump to an undefined local label (a name starting with L, not kept
# without -L) is a user error: nd500-as prints "Bad expression" under the
# source line and exits with 1. It used to crash with a segmentation
# fault there, because the message functions in errors.c were K&R
# functions with int parameters and cut the message pointer to 32 bits.
# With -L the label is kept as a symbol, so it is an undefined external
# and the file assembles.

TESTDIR="$(cd "$(dirname "$0")" && pwd)"
ASSEMBLER="${ASSEMBLER:-$TESTDIR/../../../bin/nd500-as}"
WORK="$TESTDIR/work"
mkdir -p "$WORK"
OBJ="$WORK/undefined_label.o"
PASS=0
FAIL=0

check() {   # check NAME EXPECTED GOT
	if [ "$2" = "$3" ]; then
		echo "PASS: $1"
		PASS=$((PASS + 1))
	else
		echo "FAIL: $1"
		echo "  Expected: $2"
		echo "  Got:      $3"
		FAIL=$((FAIL + 1))
	fi
}

ERR=$("$ASSEMBLER" -o "$OBJ" "$TESTDIR/undefined_label.s" </dev/null 2>&1)
RC=$?
check "without -L: exit status 1 (not a crash)" 1 "$RC"
check "without -L: the message names the error" "   Fatal:   Bad expression" "$(printf "%s\n" "$ERR" | grep -a "Fatal:")"
check "without -L: the source line is shown" yes "$(printf "%s\n" "$ERR" | grep -a -q "go L2" && echo yes)"

"$ASSEMBLER" -L -o "$OBJ" "$TESTDIR/undefined_label.s" </dev/null >/dev/null 2>&1
check "with -L: assembles (L2 an undefined external)" 0 "$?"

rm -rf "$WORK"
echo "Passed: $PASS  Failed: $FAIL"
[ "$FAIL" -eq 0 ]
