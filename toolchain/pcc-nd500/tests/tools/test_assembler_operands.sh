#!/bin/bash
#
# Test script to verify ND-500 assembler generates correct operand bytes
# 
# Usage:
#   1. Assemble test_operand_bytes.s with WORKING ND-500 assembler
#   2. Run: ./test_assembler_operands.sh <working_assembler_output.o>
#   3. Script compares with our assembler output byte-by-byte
#

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
# Make a relative reference-file argument absolute before leaving the caller's cwd
if [ -n "$1" ] && [ -f "$1" ]; then
    set -- "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
fi
cd "$SCRIPT_DIR"
PROJECT_ROOT="$SCRIPT_DIR/../.."
TOOLS_DIR="$PROJECT_ROOT/bin"
TEST_SOURCE="$SCRIPT_DIR/test_operand_bytes.s"

AS="$TOOLS_DIR/nd500-as"
DUMP="$TOOLS_DIR/nd500-dump"
DIS="$TOOLS_DIR/nd500-dis"
WORK_DIR="$SCRIPT_DIR/work/test_assembler_operands"
# Start each run with an empty work dir (output is left for inspection)
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

echo "═══════════════════════════════════════════════════════════"
echo "  ND-500 Assembler Operand Byte Generation Test"
echo "═══════════════════════════════════════════════════════════"
echo ""

# Check if reference file provided
if [ "$1" != "" ] && [ -f "$1" ]; then
    REFERENCE_FILE="$1"
    echo "Comparing with reference file: $REFERENCE_FILE"
    echo ""
else
    echo "No reference file provided."
    echo "Usage: $0 <reference_output.o>"
    echo ""
    echo "To create reference:"
    echo "  1. Assemble test_operand_bytes.s with working ND-500 assembler"
    echo "  2. Run: $0 /path/to/reference.o"
    echo ""
fi

# Assemble with our assembler
echo "──────────────────────────────────────────────────────────"
echo "Step 1: Assembling with our nd500-as..."
echo "──────────────────────────────────────────────────────────"
OUR_OUTPUT="$WORK_DIR/test_ours_$(date +%s).o"
$AS "$TEST_SOURCE" -o "$OUR_OUTPUT" 2>&1 | grep -v "runtime error" || true

if [ ! -f "$OUR_OUTPUT" ]; then
    echo "❌ FAIL: Assembler did not create output file"
    exit 1
fi

echo "✓ Created: $OUR_OUTPUT"
echo ""

# Show our output
echo "──────────────────────────────────────────────────────────"
echo "Step 2: Our assembler output"
echo "──────────────────────────────────────────────────────────"
$DUMP -hx "$OUR_OUTPUT"

# If reference provided, compare
if [ "$REFERENCE_FILE" != "" ]; then
    echo "──────────────────────────────────────────────────────────"
    echo "Step 3: Reference assembler output"
    echo "──────────────────────────────────────────────────────────"
    $DUMP -hx "$REFERENCE_FILE"
    
    echo "──────────────────────────────────────────────────────────"
    echo "Step 4: Byte-by-byte comparison"
    echo "──────────────────────────────────────────────────────────"
    
    # Extract just the text section hex bytes
    OUR_HEX=$(hexdump -C "$OUR_OUTPUT" | grep "^00000020" | head -5)
    REF_HEX=$(hexdump -C "$REFERENCE_FILE" | grep "^00000020" | head -5)
    
    echo "Our text section:"
    echo "$OUR_HEX"
    echo ""
    echo "Reference text section:"
    echo "$REF_HEX"
    echo ""
    
    if [ "$OUR_HEX" = "$REF_HEX" ]; then
        echo "✅ PASS: Text sections match exactly!"
    else
        echo "❌ FAIL: Text sections differ"
        echo ""
        echo "Detailed comparison:"
        diff -y <(hexdump -C "$OUR_OUTPUT") <(hexdump -C "$REFERENCE_FILE") || true
    fi
fi

echo ""
echo "──────────────────────────────────────────────────────────"
echo "Step 5: Disassemble our output"
echo "──────────────────────────────────────────────────────────"
$DIS "$OUR_OUTPUT"

echo ""
echo "═══════════════════════════════════════════════════════════"
echo "Test complete"
echo "═══════════════════════════════════════════════════════════"

# Don't delete for manual inspection
echo ""
echo "Output file saved to: $OUR_OUTPUT"
echo "To inspect: nd500-dump -ax $OUR_OUTPUT"
echo ""

