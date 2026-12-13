#!/bin/bash
# Checks the stab entries that nd500-as writes into the symbol table.
# An entry is 12 bytes, all big-endian (src/include/nd500/a.out.h,
# struct nlist_ondisk and aout_pack_nlist): n_strx (4), n_type (1),
# n_other (1), n_desc (2), n_value (4).
# The value of a .stabd is the text location counter at that line.

TESTDIR="$(cd "$(dirname "$0")" && pwd)"
ASSEMBLER="$TESTDIR/../../../bin/nd500-as"
WORK="$TESTDIR/work"
mkdir -p "$WORK"
OBJ="$WORK/stabs.o"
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

be32() {    # be32 FILE OFFSET - read a big-endian 32-bit number
	local b
	b=$(od -An -tx1 -j "$2" -N4 "$1" | tr -d ' \n')
	echo $((16#$b))
}

entry() {   # entry INDEX - the 12 bytes of one symbol table entry as hex
	od -An -tx1 -j $((SYMOFF + 12 * $1)) -N12 "$OBJ" | tr -d '\n' | sed 's/^ //'
}

if ! "$ASSEMBLER" -o "$OBJ" "$TESTDIR/stabs.s" </dev/null; then
	echo "FAIL: assembly failed"
	exit 1
fi

# a.out header: 8 big-endian words, magic text data bss syms entry trsize drsize
TEXT=$(be32 "$OBJ" 4)
DATA=$(be32 "$OBJ" 8)
SYMS=$(be32 "$OBJ" 16)
TRS=$(be32 "$OBJ" 24)
DRS=$(be32 "$OBJ" 28)
SYMOFF=$((32 + TEXT + DATA + TRS + DRS))
STROFF=$((SYMOFF + SYMS))
N=$((SYMS / 12))

# _start is the only ordinary symbol, it comes first; the stabs follow
# in source order.
check "symbol table holds 5 entries" 5 "$N"

# .stabs "stabs.c",0144,0,0,0 : string index points at "stabs.c"
E=$(entry 1)
check ".stabs type, other, desc, value" "64 00 00 00 00 00 00 00" "${E:12}"
STRX=$(be32 "$OBJ" $((SYMOFF + 12)))
NAME=$(dd if="$OBJ" bs=1 skip=$((STROFF + STRX)) count=7 2>/dev/null)
check ".stabs string index (big-endian) names the string" "stabs.c" "$NAME"

# .stabd 0104,0,5 before the first instruction: value 0
check ".stabd line 5 at text offset 0" "00 00 00 00 44 00 00 05 00 00 00 00" "$(entry 2)"

# .stabd 0104,0,0x123 after "w1 := \$42": value is that instruction's length
LEN1=$(be32 "$OBJ" $((SYMOFF + 12 * 3 + 8)))
check ".stabd line 0x123 desc and type" "00 00 00 00 44 00 01 23" "$(entry 3 | cut -c1-23)"
if [ "$LEN1" -gt 0 ] && [ "$LEN1" -lt "$TEXT" ]; then
	check ".stabd value is a text offset inside the text (big-endian)" ok ok
else
	check ".stabd value is a text offset inside the text (big-endian)" "0 < value < $TEXT" "$LEN1"
fi

# .stabn 0104,0,7,0x1234
check ".stabn line 7 value 0x1234" "00 00 00 00 44 00 00 07 00 00 12 34" "$(entry 4)"

echo "Passed: $PASS  Failed: $FAIL"
[ "$FAIL" -eq 0 ]
