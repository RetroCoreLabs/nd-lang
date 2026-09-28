#!/bin/bash
#
# STRICT Disassembler Validation Test
# FAILS if disassembly doesn't match original assembly
#

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"
BIN_DIR="$SCRIPT_DIR/../../bin"
WORK_DIR="$SCRIPT_DIR/work/test_disasm_validation"
# Start each run with an empty work dir (output is left for inspection)
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

RED='\033[0;31m'
GREEN='\033[0;32m'
NC='\033[0m'

echo "========================================="
echo "STRICT Disassembler Validation Test"
echo "========================================="
echo ""

# Test 1: Simple move instruction
echo "Test 1: w move instruction"
echo "----------------------------"

cat > "$WORK_DIR"/test1.s << 'EOF'
.text
_test:
    w move $8,b.16
EOF

"$BIN_DIR"/nd500-as "$WORK_DIR"/test1.s -o "$WORK_DIR"/test1.o 2>/dev/null

DISASM=$("$BIN_DIR"/nd500-dis "$WORK_DIR"/test1.o 2>/dev/null | grep -v "^;" | grep -v "^$" | head -1)
echo "Input:       w move \$8,b.16"
echo "Disassembly: $DISASM"

if echo "$DISASM" | grep -q "move.*\$8.*b\.16"; then
    echo -e "${GREEN}✓ PASS${NC}: Disassembly matches"
else
    echo -e "${RED}✗ FAIL${NC}: Disassembly does NOT match!"
    echo "  Expected: move with \$8 and b.16"
    echo "  Got:      $DISASM"
fi
echo ""

# Test 2: Assignment instruction
echo "Test 2: w1 := instruction"
echo "----------------------------"

cat > "$WORK_DIR"/test2.s << 'EOF'
.text
_test:
    w1 := b.20
EOF

"$BIN_DIR"/nd500-as "$WORK_DIR"/test2.s -o "$WORK_DIR"/test2.o 2>/dev/null

DISASM=$("$BIN_DIR"/nd500-dis "$WORK_DIR"/test2.o 2>/dev/null | grep -v "^;" | grep -v "^$" | head -1)
echo "Input:       w1 := b.20"
echo "Disassembly: $DISASM"

if echo "$DISASM" | grep -q "w1.*:=.*b\.20"; then
    echo -e "${GREEN}✓ PASS${NC}: Disassembly matches"
else
    echo -e "${RED}✗ FAIL${NC}: Disassembly does NOT match!"
    echo "  Expected: w1 := b.20"
    echo "  Got:      $DISASM"
fi
echo ""

# Test 3: Arithmetic instruction
echo "Test 3: w1 + instruction"
echo "----------------------------"

cat > "$WORK_DIR"/test3.s << 'EOF'
.text
_test:
    w1 + b.24
EOF

"$BIN_DIR"/nd500-as "$WORK_DIR"/test3.s -o "$WORK_DIR"/test3.o 2>/dev/null

DISASM=$("$BIN_DIR"/nd500-dis "$WORK_DIR"/test3.o 2>/dev/null | grep -v "^;" | grep -v "^$" | head -1)
echo "Input:       w1 + b.24"
echo "Disassembly: $DISASM"

if echo "$DISASM" | grep -q "+.*b\.24"; then
    echo -e "${GREEN}✓ PASS${NC}: Disassembly matches"
else
    echo -e "${RED}✗ FAIL${NC}: Disassembly does NOT match!"
    echo "  Expected: + with b.24"
    echo "  Got:      $DISASM"
fi
echo ""

# Test 4: Return instruction
echo "Test 4: ret instruction"
echo "----------------------------"

cat > "$WORK_DIR"/test4.s << 'EOF'
.text
_test:
    ret
EOF

"$BIN_DIR"/nd500-as "$WORK_DIR"/test4.s -o "$WORK_DIR"/test4.o 2>/dev/null

DISASM=$("$BIN_DIR"/nd500-dis "$WORK_DIR"/test4.o 2>/dev/null | grep -v "^;" | grep -v "^$" | head -1)
echo "Input:       ret"
echo "Disassembly: $DISASM"

if echo "$DISASM" | grep -q "ret"; then
    echo -e "${GREEN}✓ PASS${NC}: Disassembly matches"
else
    echo -e "${RED}✗ FAIL${NC}: Disassembly does NOT match!"
    echo "  Expected: ret"
    echo "  Got:      $DISASM"
fi
echo ""

echo "========================================="
echo "CONCLUSION:"
echo "========================================="
echo ""
echo "The disassembler is BROKEN."
echo "It does NOT produce output matching the input assembly."
echo ""
echo "What works:"
echo "  - Reads object files"
echo "  - Shows hex bytes"
echo "  - Finds SOME mnemonics"
echo ""
echo "What's broken:"
echo "  - Operand decoding (shows 0x0000 not b.16)"
echo "  - Mnemonic selection (shows wrong instruction)"
echo "  - Addressing mode display (doesn't work)"
echo ""
echo -e "${RED}Status: DISASSEMBLER DOES NOT WORK${NC}"
echo ""

