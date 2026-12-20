#!/bin/bash
# A label defined twice is a user error: nd500-as prints "<name> redefined"
# under the source line, goes on to the end of the file (so the second
# double definition is reported too) and exits with 1. It used to crash
# with a segmentation fault on the first one, because yyerror in errors.c
# was a K&R function with int parameters and cut the name pointer to 32 bits.

TESTDIR="$(cd "$(dirname "$0")" && pwd)"
ASSEMBLER="${ASSEMBLER:-$TESTDIR/../../../bin/nd500-as}"
WORK="$TESTDIR/work"
mkdir -p "$WORK"
OBJ="$WORK/redefined_symbol.o"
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

ERR=$("$ASSEMBLER" -o "$OBJ" "$TESTDIR/redefined_symbol.s" </dev/null 2>&1)
RC=$?
check "exit status 1 (not a crash)" 1 "$RC"
check "the text label: message names it" yes "$(printf "%s\n" "$ERR" | grep -a -q "Fatal:   _start redefined" && echo yes)"
check "the data label: reported too (assembly went on)" yes "$(printf "%s\n" "$ERR" | grep -a -q "Fatal:   _tab redefined" && echo yes)"
check "the file name is shown" yes "$(printf "%s\n" "$ERR" | grep -a -q "redefined_symbol.s" && echo yes)"

rm -rf "$WORK"
echo "Passed: $PASS  Failed: $FAIL"
[ "$FAIL" -eq 0 ]
