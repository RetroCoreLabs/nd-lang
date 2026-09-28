#!/bin/bash
# Test script for nd500-gentest tool
# Tests: JSON→Assembly→Object→Binary pipeline

set -e  # Exit on error

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$SCRIPT_DIR/../.."
BIN_DIR="$ROOT_DIR/bin"
WORK_DIR="$SCRIPT_DIR/work/test_gentest"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Test counter
TESTS_PASSED=0
TESTS_FAILED=0

# Create test output directory, emptied at the start of each run
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"
cd "$WORK_DIR"

echo "========================================"
echo "ND-500 Assembly Test Generator - Full Pipeline Test"
echo "========================================"
echo ""

# Function to run a test
run_test() {
    local test_name="$1"
    local command="$2"

    echo -n "Testing: $test_name... "

    if eval "$command" > /dev/null 2>&1; then
        echo -e "${GREEN}PASS${NC}"
        ((TESTS_PASSED++))
        return 0
    else
        echo -e "${RED}FAIL${NC}"
        ((TESTS_FAILED++))
        return 1
    fi
}

# Check if JSON file is provided
if [ "$#" -eq 1 ]; then
    JSON_FILE="$1"
else
    # Use default location
    JSON_FILE="<drive-d>/ND/500/instructions/instructions.json"
fi

if [ ! -f "$JSON_FILE" ]; then
    echo -e "${RED}Error: JSON file not found: $JSON_FILE${NC}"
    echo "Usage: $0 [instructions.json]"
    echo ""
    echo "Generate JSON file first with:"
    echo "  bin/nd500-opcodes -f json -o instructions.json"
    exit 1
fi

echo "Using instruction JSON: $JSON_FILE"
echo ""

# Test 1: Generate assembly from JSON
echo "Test 1: Generate assembly test file"
echo "------------------------------------"
run_test "nd500-gentest JSON→Assembly" \
    "$BIN_DIR/nd500-gentest '$JSON_FILE' test_all_instructions.s"

if [ $? -eq 0 ]; then
    INSTR_COUNT=$(grep -c "^    " test_all_instructions.s || true)
    echo "  Generated: test_all_instructions.s with ~$INSTR_COUNT instructions"
fi
echo ""

# Test 2: Verify assembly syntax
echo "Test 2: Verify assembly file structure"
echo "---------------------------------------"

# Check for required sections
run_test "Has .data section" \
    "grep -q '^\.data' test_all_instructions.s"

run_test "Has .text section" \
    "grep -q '^\.text' test_all_instructions.s"

run_test "Has function label" \
    "grep -q '^_test_all_instructions:' test_all_instructions.s"

run_test "Has register initialization" \
    "grep -q 'w1 := .*\$' test_all_instructions.s"

run_test "Has return instruction" \
    "grep -q '^\s*ret' test_all_instructions.s"

echo ""

# Test 3: Assemble to object file
echo "Test 3: Assemble to object file (.s → .o)"
echo "------------------------------------------"

# Note: Assembler may produce warnings but should still create output
if $BIN_DIR/nd500-as test_all_instructions.s -o test_all_instructions.o 2>/dev/null; then
    if [ -f test_all_instructions.o ] && [ -s test_all_instructions.o ]; then
        echo -e "${GREEN}PASS${NC} - Assembled successfully"
        ((TESTS_PASSED++))
        OBJ_SIZE=$(stat -f%z test_all_instructions.o 2>/dev/null || stat -c%s test_all_instructions.o)
        echo "  Generated: test_all_instructions.o ($OBJ_SIZE bytes)"
    else
        echo -e "${RED}FAIL${NC} - Object file not created or empty"
        ((TESTS_FAILED++))
    fi
else
    echo -e "${YELLOW}WARN${NC} - Assembler produced errors, skipping remaining tests"
    echo "  This may be due to invalid operands or assembler bugs"
    ((TESTS_FAILED++))
fi
echo ""

# Test 4: Link to executable (if object file exists)
if [ -f test_all_instructions.o ] && [ -s test_all_instructions.o ]; then
    echo "Test 4: Link to executable (.o → binary)"
    echo "-----------------------------------------"

    if $BIN_DIR/nd500-ld test_all_instructions.o -o test_all_instructions 2>/dev/null; then
        if [ -f test_all_instructions ] && [ -s test_all_instructions ]; then
            echo -e "${GREEN}PASS${NC} - Linked successfully"
            ((TESTS_PASSED++))
            BIN_SIZE=$(stat -f%z test_all_instructions 2>/dev/null || stat -c%s test_all_instructions)
            echo "  Generated: test_all_instructions ($BIN_SIZE bytes)"
        else
            echo -e "${RED}FAIL${NC} - Binary not created or empty"
            ((TESTS_FAILED++))
        fi
    else
        echo -e "${RED}FAIL${NC} - Linker failed"
        ((TESTS_FAILED++))
    fi
    echo ""

    # Test 5: Disassemble binary
    if [ -f test_all_instructions ] && [ -s test_all_instructions ]; then
        echo "Test 5: Disassemble binary"
        echo "---------------------------"

        run_test "Disassemble with nd500-dis" \
            "$BIN_DIR/nd500-dis -x test_all_instructions > test_all_disasm.txt"

        if [ -f test_all_disasm.txt ]; then
            DISASM_LINES=$(wc -l < test_all_disasm.txt)
            echo "  Generated: test_all_disasm.txt ($DISASM_LINES lines)"
        fi
        echo ""
    fi
fi

# Summary
echo "========================================"
echo "Test Summary"
echo "========================================"
echo -e "Tests passed: ${GREEN}$TESTS_PASSED${NC}"
echo -e "Tests failed: ${RED}$TESTS_FAILED${NC}"
echo ""

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "${GREEN}✓ All tests passed!${NC}"
    echo ""
    echo "Complete pipeline verified:"
    echo "  JSON → Assembly → Object → Binary → Disassembly"
    echo ""
    echo "Files generated in: $WORK_DIR"
    exit 0
else
    echo -e "${YELLOW}⚠ Some tests failed${NC}"
    echo ""
    echo "This may indicate:"
    echo "  - Invalid operand combinations in generated assembly"
    echo "  - Assembler bugs with certain instruction variants"
    echo "  - Missing instruction support"
    echo ""
    echo "Generated files are in: $WORK_DIR"
    exit 1
fi
