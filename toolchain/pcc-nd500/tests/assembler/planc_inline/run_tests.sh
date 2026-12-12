#!/bin/bash
# Instruction forms that the real ND-500 PLANC compiler (PLANC-500 G, run
# in the nd500x emulator) takes in inline assembly ($* lines), and the
# bytes it writes for them, read from its object (NRF) file. nd500-as must
# write the same bytes for the same instruction.
#
# 1. A constant in a place that is written to: $* W1 =: 5, W STZ 6,
#    W MOVE n,5 ... The ND-500 Reference Manual ND-05.009.4 says the CPU
#    traps on it (IOS, scanned pages 75 and 118), but the operand has an
#    encoding and PLANC-500 G writes it. nd500-as used to stop with
#    "Operand 1 - invalid type"; it now writes the bytes and a warning.
# 2. BY RHOLE (ND-05.009.4 section 16.26.1, 0FE9EH).
# 3. CES =: and CAS =: (no opcode in the manual; FE 56 and FE 57 are the
#    bytes PLANC-500 G writes).
#
# Each case is one line in its own file; the text segment is compared
# byte for byte (the a.out text is padded to an even length with 00).

TESTDIR="$(cd "$(dirname "$0")" && pwd)"
ASSEMBLER="${ASSEMBLER:-$TESTDIR/../../../bin/nd500-as}"
WORK="$TESTDIR/work"
mkdir -p "$WORK"
PASS=0
FAIL=0

# case LINE EXPECTED-TEXT-BYTES [warn]
case_bytes() {
	local src="$WORK/t.s" obj="$WORK/t.o" err="$WORK/t.err" got n rc
	printf '\t.data\nn:\t.long 0\nm:\t.long 0\n\t.text\nf:\t%s\n' "$1" >"$src"
	rm -f "$obj"
	"$ASSEMBLER" -o "$obj" "$src" </dev/null >"$err" 2>&1
	rc=$?
	if [ "$rc" -ne 0 ] || [ ! -f "$obj" ]; then
		echo "FAIL: $1"
		echo "  exit $rc: $(grep -a 'Fatal:' "$err" | head -1)"
		FAIL=$((FAIL + 1))
		return
	fi
	n=$(od -A n -t u4 --endian=big -j 4 -N 4 "$obj" | tr -d ' ')
	got=$(od -A n -t x1 -j 32 -N "$n" "$obj" | tr -s ' \n' ' ' | sed 's/^ //; s/ $//')
	if [ "$got" != "$2" ]; then
		echo "FAIL: $1"
		echo "  Expected: $2"
		echo "  Got:      $got"
		FAIL=$((FAIL + 1))
		return
	fi
	if [ "$3" = warn ] && ! grep -a -q "Warning: Operand .* a constant where the CPU allows none" "$err"; then
		echo "FAIL: $1 (no warning about the constant)"
		FAIL=$((FAIL + 1))
		return
	fi
	if [ "$3" != warn ] && grep -a -q "Warning:" "$err"; then
		echo "FAIL: $1 (a warning where none belongs: $(grep -a 'Warning:' "$err" | head -1))"
		FAIL=$((FAIL + 1))
		return
	fi
	echo "PASS: $1 -> $got"
	PASS=$((PASS + 1))
}

# A constant in a place that is written to. Bytes of PLANC-500 G.
case_bytes 'w1 =: $5'      '20 05' warn
case_bytes 'w stz $6'      '4a 06' warn
case_bytes 'by stz $7'     '48 07' warn
case_bytes 'h1 =: $8'      'fc 10 08 00' warn
case_bytes 'f1 =: $9'      '24 09' warn
case_bytes 'd1 =: $10'     '28 0a' warn
case_bytes 'w1 =: $100'    '20 cd 64 00' warn
case_bytes 'w1 =: $1000'   '20 ce 03 e8' warn
case_bytes 'w1 =: $100000' '20 cf 00 01 86 a0' warn
case_bytes 'w move n,$5'   '1a c4 00 00 00 00 05 00' warn

# A constant that is read is no change and gets no warning.
case_bytes 'w1 := $5'      '0c 05'
case_bytes 'w move $5,n'   '1a 05 c4 00 00 00 00 00'

# Words that were missing.
case_bytes 'by rhole n,m'  'fe 9e c4 00 00 00 00 c4 00 00 00 04'
case_bytes 'ces =: n'      'fe 56 c4 00 00 00 00 00'
case_bytes 'cas =: n'      'fe 57 c4 00 00 00 00 00'

rm -rf "$WORK"
echo "Passed: $PASS  Failed: $FAIL"
[ "$FAIL" -eq 0 ]
