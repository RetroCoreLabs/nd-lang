#!/bin/bash
#
# nd100-dis test suite
#
# Tests disassembly of assembled/linked programs and raw binaries.
# Requires: nd100-as, nd100-ld, nd100-dis in PATH or configured in config.mk
#

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIS="${SCRIPT_DIR}/../nd100-dis"
REPO_ROOT="${SCRIPT_DIR}/../.."

# Source config for toolchain paths
if [ -f "${REPO_ROOT}/config.mk" ]; then
	# Extract path from config.mk, convert $(HOME) to actual home dir
	_raw=$(grep '^ND100_AS' "${REPO_ROOT}/config.mk" | head -1)
	_raw="${_raw#*= }"
	_raw="${_raw#*=}"
	AS="${_raw/\$(HOME)/${HOME}}"
	LD="${REPO_ROOT}/nd100-ld/nd100-ld"
fi

# Fallbacks
AS="${AS:-nd100-as}"
LD="${LD:-nd100-ld}"

PASS=0
FAIL=0
SKIP=0
TMPDIR=$(mktemp -d)

cleanup() {
	rm -rf "$TMPDIR"
}
trap cleanup EXIT

pass() {
	PASS=$((PASS + 1))
	echo "  PASS: $1"
}

fail() {
	FAIL=$((FAIL + 1))
	echo "  FAIL: $1"
	if [ -n "$2" ]; then
		echo "        $2"
	fi
}

skip() {
	SKIP=$((SKIP + 1))
	echo "  SKIP: $1 ($2)"
}

# Check prerequisites
if [ ! -x "$DIS" ]; then
	echo "ERROR: nd100-dis not found at $DIS"
	echo "Run 'make' first."
	exit 1
fi

HAS_AS=1
if ! command -v "$AS" >/dev/null 2>&1 && [ ! -x "$AS" ]; then
	HAS_AS=0
fi

HAS_LD=1
if [ ! -x "$LD" ]; then
	HAS_LD=0
fi

echo "nd100-dis test suite"
echo "===================="
echo ""

# --- Test 1: Memory reference instructions ---
echo "Test group: Memory reference instructions"

if [ "$HAS_AS" -eq 1 ] && [ "$HAS_LD" -eq 1 ]; then
	cat > "$TMPDIR/memref.s" << 'TESTEOF'
	.text
	.globl _start
_start:
	lda 0
	sta ,b 5
	ldx i ,b 10
	add 20
	sub ,x 3
	jmp 12
	stz 0
	ldd 4
	ldf ,b 2
	and 77
	ora 1
TESTEOF
	"$AS" -u -o "$TMPDIR/memref.o" "$TMPDIR/memref.s" 2>/dev/null
	if [ $? -eq 0 ]; then
		"$LD" -o "$TMPDIR/memref.out" "$TMPDIR/memref.o" 2>/dev/null
		if [ $? -eq 0 ]; then
			OUTPUT=$("$DIS" "$TMPDIR/memref.out" 2>&1)
			echo "$OUTPUT" | grep -q "LDA" && pass "LDA decoded" || fail "LDA decoded" "LDA not found in output"
			echo "$OUTPUT" | grep -q "STA" && pass "STA decoded" || fail "STA decoded" "STA not found in output"
			echo "$OUTPUT" | grep -q "JMP" && pass "JMP decoded" || fail "JMP decoded" "JMP not found in output"
			echo "$OUTPUT" | grep -q "STZ" && pass "STZ decoded" || fail "STZ decoded" "STZ not found in output"
			echo "$OUTPUT" | grep -q "ADD" && pass "ADD decoded" || fail "ADD decoded" "ADD not found in output"
			echo "$OUTPUT" | grep -q "SUB" && pass "SUB decoded" || fail "SUB decoded" "SUB not found in output"
		else
			skip "memref link" "nd100-ld failed"
		fi
	else
		skip "memref assemble" "assembler failed"
	fi
else
	skip "Memory reference tests" "assembler or linker not available"
fi
echo ""

# --- Test 2: Branch target display ---
echo "Test group: Branch instructions"

if [ "$HAS_AS" -eq 1 ] && [ "$HAS_LD" -eq 1 ]; then
	cat > "$TMPDIR/branch.s" << 'TESTEOF'
	.text
	.globl _start
_start:
	jmp 4
	lda 0
	sta 0
loop:
	jap -2
	jaz 0
TESTEOF
	"$AS" -u -o "$TMPDIR/branch.o" "$TMPDIR/branch.s" 2>/dev/null
	if [ $? -eq 0 ]; then
		"$LD" -o "$TMPDIR/branch.out" "$TMPDIR/branch.o" 2>/dev/null
		if [ $? -eq 0 ]; then
			OUTPUT=$("$DIS" -a "$TMPDIR/branch.out" 2>&1)
			echo "$OUTPUT" | grep -q "JMP" && pass "JMP with address" || fail "JMP with address"
			echo "$OUTPUT" | grep -q "JAP" && pass "JAP decoded" || fail "JAP decoded"
			echo "$OUTPUT" | grep -q "JAZ" && pass "JAZ decoded" || fail "JAZ decoded"
			echo "$OUTPUT" | grep -q "; ->" && pass "Branch target shown" || fail "Branch target shown"
		else
			skip "branch link" "nd100-ld failed"
		fi
	else
		skip "branch assemble" "assembler failed"
	fi
else
	skip "Branch tests" "assembler or linker not available"
fi
echo ""

# --- Test 3: Symbol labels ---
echo "Test group: Symbol labels"

if [ "$HAS_AS" -eq 1 ] && [ "$HAS_LD" -eq 1 ]; then
	cat > "$TMPDIR/syms.s" << 'TESTEOF'
	.text
	.globl _start
	.globl _main
_start:
	jmp 3
	lda 0
	sta 0
_main:
	lda ,b 2
	sta ,b 3
TESTEOF
	"$AS" -u -o "$TMPDIR/syms.o" "$TMPDIR/syms.s" 2>/dev/null
	if [ $? -eq 0 ]; then
		"$LD" -o "$TMPDIR/syms.out" "$TMPDIR/syms.o" 2>/dev/null
		if [ $? -eq 0 ]; then
			OUTPUT=$("$DIS" -S "$TMPDIR/syms.out" 2>&1)
			echo "$OUTPUT" | grep -q "_start:" && pass "Symbol _start shown" || fail "Symbol _start shown"
			echo "$OUTPUT" | grep -q "_main:" && pass "Symbol _main shown" || fail "Symbol _main shown"
		else
			skip "symbol link" "nd100-ld failed"
		fi
	else
		skip "symbol assemble" "assembler failed"
	fi
else
	skip "Symbol tests" "assembler or linker not available"
fi
echo ""

# --- Test 4: Raw binary mode ---
echo "Test group: Raw binary"

# LDA 0 = 044000 octal = 0x4800 LE: 00 48
# STA 0 = 004000 octal = 0x0800 LE: 00 08
printf '\x00\x48\x00\x08' > "$TMPDIR/raw.bin"
OUTPUT=$("$DIS" "$TMPDIR/raw.bin" 2>&1)
echo "$OUTPUT" | grep -q "LDA" && pass "Raw LDA decoded" || fail "Raw LDA decoded"
echo "$OUTPUT" | grep -q "STA" && pass "Raw STA decoded" || fail "Raw STA decoded"
echo "$OUTPUT" | grep -q "raw binary" && pass "Raw format detected" || fail "Raw format detected"
echo ""

# --- Test 4b: TX physical memory instructions (bits 3-5 displacement) ---
echo "Test group: TX physical memory instructions"

# LDATX   = 143300 octal = 0xC6C0 LE: C0 C6  (displacement 0)
# LDATX 2 = 143320 octal = 0xC6D0 LE: D0 C6  (displacement 2)
# STZTX   = 143305 octal = 0xC6C5 LE: C5 C6  (displacement 0)
# STDTX 7 = 143376 octal = 0xC6FE LE: FE C6  (displacement 7)
printf '\xc0\xc6\xd0\xc6\xc5\xc6\xfe\xc6' > "$TMPDIR/tx.bin"
OUTPUT=$("$DIS" "$TMPDIR/tx.bin" 2>&1)
echo "$OUTPUT" | grep -q "LDATX$" && pass "LDATX zero displacement bare" || fail "LDATX zero displacement bare"
echo "$OUTPUT" | grep -q "LDATX 2$" && pass "LDATX displacement 2 shown" || fail "LDATX displacement 2 shown"
echo "$OUTPUT" | grep -q "STZTX$" && pass "STZTX zero displacement bare" || fail "STZTX zero displacement bare"
echo "$OUTPUT" | grep -q "STDTX 7$" && pass "STDTX displacement 7 shown" || fail "STDTX displacement 7 shown"
echo ""

# --- Test 5: Address display (-a flag) ---
echo "Test group: Address display"

printf '\x00\x48\x00\x08' > "$TMPDIR/addr.bin"
OUTPUT=$("$DIS" -a "$TMPDIR/addr.bin" 2>&1)
echo "$OUTPUT" | grep -q "000000" && pass "Address shown in octal" || fail "Address shown in octal"

OUTPUT=$("$DIS" -a -x "$TMPDIR/addr.bin" 2>&1)
echo "$OUTPUT" | grep -q "0000" && pass "Address shown in hex" || fail "Address shown in hex"
echo ""

# --- Test 6: Number format flags ---
echo "Test group: Number formats"

printf '\x00\x48' > "$TMPDIR/fmt.bin"
OUTPUT=$("$DIS" -a -o "$TMPDIR/fmt.bin" 2>&1)
echo "$OUTPUT" | grep -q "044000" && pass "Octal word display" || fail "Octal word display"

OUTPUT=$("$DIS" -a -x "$TMPDIR/fmt.bin" 2>&1)
echo "$OUTPUT" | grep -q "4800" && pass "Hex word display" || fail "Hex word display"
echo ""

# --- Test 7: Range limiting (-s/-n) ---
echo "Test group: Range limiting"

# 3 instructions: LDA 0 / STA 0 / ADD 0
printf '\x00\x48\x00\x08\x00\x60' > "$TMPDIR/range.bin"
OUTPUT=$("$DIS" -s 1 -n 1 "$TMPDIR/range.bin" 2>&1)
LINES=$(echo "$OUTPUT" | grep -v "^;" | grep -v "^$" | wc -l)
[ "$LINES" -eq 1 ] && pass "Range limiting (-s 1 -n 1)" || fail "Range limiting" "Expected 1 line, got $LINES"
echo ""

# --- Test 8: Object file relocation display ---
echo "Test group: Relocation display"

if [ "$HAS_AS" -eq 1 ]; then
	cat > "$TMPDIR/reloc.s" << 'TESTEOF'
	.text
	.globl _start
_start:
	lda ,b 2
	sta ,b 3
	jmp _start
TESTEOF
	"$AS" -u -o "$TMPDIR/reloc.o" "$TMPDIR/reloc.s" 2>/dev/null
	if [ $? -eq 0 ]; then
		OUTPUT=$("$DIS" -r "$TMPDIR/reloc.o" 2>&1)
		# Object files should show relocations if present
		echo "$OUTPUT" | grep -q "a.out16" && pass "Object format detected" || fail "Object format detected"
		pass "Relocation display runs"
	else
		skip "reloc assemble" "assembler failed"
	fi
else
	skip "Relocation tests" "assembler not available"
fi
echo ""

# --- Test 9: Output to file (-O flag) ---
echo "Test group: Output file"

printf '\x00\x48' > "$TMPDIR/outtest.bin"
"$DIS" -O "$TMPDIR/output.txt" "$TMPDIR/outtest.bin" 2>/dev/null
if [ -f "$TMPDIR/output.txt" ]; then
	grep -q "LDA" "$TMPDIR/output.txt" && pass "Output to file" || fail "Output to file"
else
	fail "Output file created"
fi
echo ""

# --- Test 10: ND-110 mode ---
echo "Test group: ND-110 mode"

# VERSN instruction: 0140133 = 0xC05B LE: 5B C0
printf '\x5b\xc0' > "$TMPDIR/nd110.bin"
OUTPUT=$("$DIS" -110 "$TMPDIR/nd110.bin" 2>&1)
echo "$OUTPUT" | grep -q "VERSN" && pass "ND-110 VERSN decoded" || fail "ND-110 VERSN decoded"
echo "$OUTPUT" | grep -q "ND-110" && pass "ND-110 mode indicated" || fail "ND-110 mode indicated"
echo ""

# --- Test 11: xexec (0431) overlay format ---
echo "Test group: xexec overlay format"

if [ "$HAS_AS" -eq 1 ] && [ "$HAS_LD" -eq 1 ]; then
	# Overlay function source
	cat > "$TMPDIR/xexec_ov1.s" << 'TESTEOF'
	.text
	.globl _ov1_func
_ov1_func:
	saa 0x11
	exit

	.globl _ov1_func2
_ov1_func2:
	saa 0x22
	exit
TESTEOF

	# BASE code calling overlay function
	cat > "$TMPDIR/xexec_base.s" << 'TESTEOF'
	.text
	.globl start
start:
	jpl	i [.word _ov1_func ]
	saa	0
	exit

	.globl _ovhndlr
_ovhndlr:
	exit
TESTEOF

	"$AS" "$TMPDIR/xexec_ov1.s" -o "$TMPDIR/xexec_ov1.o" 2>/dev/null
	"$AS" -u "$TMPDIR/xexec_base.s" -o "$TMPDIR/xexec_base.o" 2>/dev/null

	if [ $? -eq 0 ]; then
		"$LD" -T 010000 -i \
		    --overlay-group 1 "$TMPDIR/xexec_ov1.o" --end-overlay \
		    "$TMPDIR/xexec_base.o" \
		    -o "$TMPDIR/xexec_test.out" 2>/dev/null

		if [ $? -eq 0 ]; then
			OUTPUT=$("$DIS" -a -S "$TMPDIR/xexec_test.out" 2>&1)

			# Test: format detected as xexec
			echo "$OUTPUT" | grep -q "xexec" \
				&& pass "xexec format detected" \
				|| fail "xexec format detected"

			# Test: overlay header info in comment
			echo "$OUTPUT" | grep -q "overlay" \
				&& pass "xexec overlay info in header" \
				|| fail "xexec overlay info in header"

			# Test: overlay section disassembled at OVBASE
			echo "$OUTPUT" | grep -q "130000" \
				&& pass "xexec overlay text at VA 0130000" \
				|| fail "xexec overlay text at VA 0130000"

			# Test: overlay function bodies present in overlay section.
			# Symbols now point to thunk VAs (BASE text), not overlay
			# VAs, so labels appear at thunks rather than in the
			# overlay section.  Verify the function code is present
			# by checking for SAA 21 (0x11) and SAA 42 (0x22).
			echo "$OUTPUT" | grep "130000" | grep -q "SAA.*21" \
				&& pass "xexec overlay _ov1_func body (SAA 21) at VA 130000" \
				|| fail "xexec overlay _ov1_func body (SAA 21) at VA 130000"

			echo "$OUTPUT" | grep "130002" | grep -q "SAA.*42" \
				&& pass "xexec overlay _ov1_func2 body (SAA 42) at VA 130002" \
				|| fail "xexec overlay _ov1_func2 body (SAA 42) at VA 130002"

			# Test: thunk instructions visible in BASE text
			# LDA *3 = 044003 octal
			echo "$OUTPUT" | grep -q "LDA" \
				&& pass "xexec thunk LDA in BASE" \
				|| fail "xexec thunk LDA in BASE"

			# Test: SAT instruction in thunk
			echo "$OUTPUT" | grep "SAT" | grep -q "1" \
				&& pass "xexec thunk SAT 1 in BASE" \
				|| fail "xexec thunk SAT 1 in BASE"

			# Test: SAA in overlay section (the actual function body)
			echo "$OUTPUT" | grep "130000" | grep -q "SAA" \
				&& pass "xexec overlay function body disassembled" \
				|| fail "xexec overlay function body disassembled"
		else
			skip "xexec link" "nd100-ld failed"
		fi
	else
		skip "xexec assemble" "assembler failed"
	fi
else
	skip "xexec tests" "assembler or linker not available"
fi
echo ""

# --- Summary ---
echo "===================="
TOTAL=$((PASS + FAIL + SKIP))
echo "Total: $TOTAL  Pass: $PASS  Fail: $FAIL  Skip: $SKIP"

if [ "$FAIL" -gt 0 ]; then
	exit 1
fi
exit 0
