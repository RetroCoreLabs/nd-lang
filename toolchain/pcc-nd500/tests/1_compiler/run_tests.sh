#!/bin/bash
# PCC-ND500 Compiler Test Suite Runner
# Tests compilation of C files to assembly

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Counters
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0
SKIPPED_TESTS=0

# Get absolute paths (derived from this script's location, not the caller's cwd)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"
TEST_DIR="$SCRIPT_DIR"
BIN_DIR="$(cd "$SCRIPT_DIR/../../bin" && pwd)"
COMPILER="$BIN_DIR/cc"

# Generated assembly goes under work/<category>/, never next to the .c sources.
# Emptied at the start of each run; left in place afterwards for inspection.
WORK_DIR="$SCRIPT_DIR/work"
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR"

# Test results file
RESULTS_FILE="$TEST_DIR/test_results.txt"
rm -f "$RESULTS_FILE"

# Function to print colored output
print_success() {
    echo -e "${GREEN}✅ PASS${NC} $1"
    echo "PASS: $1" >> "$RESULTS_FILE"
}

print_failure() {
    echo -e "${RED}❌ FAIL${NC} $1"
    echo "FAIL: $1" >> "$RESULTS_FILE"
}

print_skip() {
    echo -e "${YELLOW}⏭️  SKIP${NC} $1"
    echo "SKIP: $1" >> "$RESULTS_FILE"
}

print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

# Function to test if a C file compiles successfully
test_compile() {
    local test_file="$1"
    local relative_path="${test_file#./}"
    local test_name=$(basename "$test_file" .c)
    local category=$(dirname "$relative_path")
    local asm_file="${test_name}.s"

    TOTAL_TESTS=$((TOTAL_TESTS + 1))

    # Check if source file exists
    if [ ! -f "$test_file" ]; then
        print_skip "$relative_path (not found)"
        SKIPPED_TESTS=$((SKIPPED_TESTS + 1))
        return
    fi

    # Change to the category's work directory (cc doesn't respect -o
    # directory paths and writes the .s into the current directory)
    mkdir -p "$WORK_DIR/$category"
    pushd "$WORK_DIR/$category" > /dev/null 2>&1
    
    # Try to compile (use -B to specify pass locations)
    if "$COMPILER" -B"$BIN_DIR"/ -S "$SCRIPT_DIR/$relative_path" -o "$asm_file" 2>/dev/null; then
        # Check if assembly file was generated
        if [ -f "$asm_file" ] && [ -s "$asm_file" ]; then
            print_success "$relative_path"
            PASSED_TESTS=$((PASSED_TESTS + 1))
        else
            print_failure "$relative_path (empty assembly)"
            FAILED_TESTS=$((FAILED_TESTS + 1))
        fi
    else
        print_failure "$relative_path"
        FAILED_TESTS=$((FAILED_TESTS + 1))
        # Show compilation error
        echo "  Error:" >> "$RESULTS_FILE"
        "$COMPILER" -B"$BIN_DIR"/ -S "$SCRIPT_DIR/$relative_path" -o "$asm_file" 2>&1 | head -3 >> "$RESULTS_FILE"
    fi
    
    popd > /dev/null 2>&1
}

# Function to run tests in a category
run_category() {
    local category="$1"
    local category_name="$2"
    
    echo ""
    echo "========================================"
    echo "  $category_name"
    echo "========================================"
    echo ""
    echo "======== $category_name ========" >> "$RESULTS_FILE"
    
    # Find all .c files in category
    local test_files=$(find "$category" -maxdepth 1 -name "test_*.c" | sort)
    
    if [ -z "$test_files" ]; then
        print_info "No tests in $category"
        return
    fi
    
    for test_file in $test_files; do
        test_compile "$test_file"
    done
}

# Main test execution
echo ""
echo "========================================"
echo "PCC-ND500 Compiler Test Suite"
echo "========================================"
echo "Compiler: $COMPILER"
echo "Date: $(date)"
echo ""

# Check if compiler exists
if [ ! -f "$COMPILER" ]; then
    echo -e "${RED}ERROR:${NC} Compiler not found at $COMPILER"
    echo "Please build the compiler first: cd ../../src/compiler && make"
    exit 1
fi

# Run tests by category
run_category "arithmetic" "Arithmetic Operations"
run_category "control_flow" "Control Flow"
run_category "functions" "Functions"
run_category "pointers" "Pointers"
run_category "arrays" "Arrays"
run_category "structs" "Structures & Unions"
run_category "types" "Type System"
run_category "logic" "Logical & Bitwise Operations"
run_category "preprocessor" "Preprocessor"
run_category "expressions" "Complex Expressions"
run_category "edge_cases" "Edge Cases"

# Print summary
echo ""
echo "========================================"
echo "Test Summary"
echo "========================================"
echo "Total tests:   $TOTAL_TESTS"
echo -e "Passed:        ${GREEN}$PASSED_TESTS${NC}"
echo -e "Failed:        ${RED}$FAILED_TESTS${NC}"
echo -e "Skipped:       ${YELLOW}$SKIPPED_TESTS${NC}"
echo ""
echo "Results saved to: $RESULTS_FILE"
echo ""

# Write summary to results file
echo "" >> "$RESULTS_FILE"
echo "======== SUMMARY ========" >> "$RESULTS_FILE"
echo "Total: $TOTAL_TESTS, Passed: $PASSED_TESTS, Failed: $FAILED_TESTS, Skipped: $SKIPPED_TESTS" >> "$RESULTS_FILE"

if [ $FAILED_TESTS -eq 0 ]; then
    if [ $SKIPPED_TESTS -eq $TOTAL_TESTS ]; then
        echo -e "${YELLOW}WARNING:${NC} All tests were skipped"
        exit 2
    else
        echo -e "${GREEN}✅ SUCCESS:${NC} All compiler tests passed!"
        exit 0
    fi
else
    echo -e "${RED}❌ FAILURE:${NC} $FAILED_TESTS test(s) failed. Check $RESULTS_FILE for details."
    exit 1
fi

