#!/bin/bash
# PCC-ND500 Test Suite Runner
# Compiles and validates all test cases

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

# Test results file
RESULTS_FILE="test_results.txt"
rm -f "$RESULTS_FILE"

# Function to print colored output
print_success() {
    echo -e "${GREEN}[PASS]${NC} $1"
    echo "[PASS] $1" >> "$RESULTS_FILE"
}

print_failure() {
    echo -e "${RED}[FAIL]${NC} $1"
    echo "[FAIL] $1" >> "$RESULTS_FILE"
}

print_skip() {
    echo -e "${YELLOW}[SKIP]${NC} $1"
    echo "[SKIP] $1" >> "$RESULTS_FILE"
}

print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

# Function to test if a C file compiles successfully
test_compile() {
    local test_file="$1"
    local test_name=$(basename "$test_file" .c)
    local asm_file="${test_name}.s"

    TOTAL_TESTS=$((TOTAL_TESTS + 1))

    # Check if source file exists
    if [ ! -f "$test_file" ]; then
        print_skip "$test_name (source file not created yet)"
        SKIPPED_TESTS=$((SKIPPED_TESTS + 1))
        return
    fi

    # Try to compile (use -B to tell cc where to find passes)
    if ../src/cc -B../src/ -S "$test_file" -o "$asm_file" 2>/dev/null; then
        # Check if assembly file was generated
        if [ -f "$asm_file" ]; then
            # Basic validation: check if file is not empty
            if [ -s "$asm_file" ]; then
                print_success "$test_name compiled successfully"
                PASSED_TESTS=$((PASSED_TESTS + 1))
            else
                print_failure "$test_name generated empty assembly"
                FAILED_TESTS=$((FAILED_TESTS + 1))
            fi
        else
            print_failure "$test_name did not generate assembly"
            FAILED_TESTS=$((FAILED_TESTS + 1))
        fi
    else
        print_failure "$test_name compilation failed"
        FAILED_TESTS=$((FAILED_TESTS + 1))
        # Show compilation error
        echo "  Error output:" >> "$RESULTS_FILE"
        ../src/cc -B../src/ -S "$test_file" -o "$asm_file" 2>&1 | head -5 >> "$RESULTS_FILE"
    fi
}

# Function to run a category of tests
run_category() {
    local category_name="$1"
    shift
    local test_files=("$@")

    echo ""
    echo "========================================"
    echo "Testing: $category_name"
    echo "========================================"
    echo ""
    echo "======================================== $category_name" >> "$RESULTS_FILE"

    for test in "${test_files[@]}"; do
        test_compile "${test}.c"
    done
}

# Main test execution
echo ""
echo "========================================"
echo "PCC-ND500 Test Suite"
echo "========================================"
echo "Compiler: ../src/cc"
echo "Date: $(date)"
echo ""

# Check if compiler exists
if [ ! -f "../src/cc" ]; then
    echo -e "${RED}ERROR:${NC} Compiler not found at ../src/cc"
    echo "Please build the compiler first: cd ../src && make"
    exit 1
fi

# Arithmetic Tests
ARITHMETIC_TESTS=(
    "test_arithmetic"
    "test_unary"
    "test_increment"
)
run_category "Arithmetic Operations" "${ARITHMETIC_TESTS[@]}"

# Logic Tests
LOGIC_TESTS=(
    "test_bitwise"
    "test_logical"
    "test_shifts"
)
run_category "Logical & Bitwise Operations" "${LOGIC_TESTS[@]}"

# Comparison Tests
COMPARISON_TESTS=(
    "test_comparisons"
)
run_category "Comparison Operations" "${COMPARISON_TESTS[@]}"

# Control Flow Tests
CONTROL_TESTS=(
    "test_if"
    "test_while"
    "test_for"
    "test_do_while"
    "test_goto"
)
run_category "Control Flow" "${CONTROL_TESTS[@]}"

# Function Tests
FUNCTION_TESTS=(
    "test_functions"
    "test_recursion"
    "test_params"
)
run_category "Functions" "${FUNCTION_TESTS[@]}"

# Pointer Tests
POINTER_TESTS=(
    "test_pointers"
    "test_pointer_arith"
    "test_char_ptr"
)
run_category "Pointers" "${POINTER_TESTS[@]}"

# Array Tests
ARRAY_TESTS=(
    "test_arrays"
    "test_multidim_arrays"
    "test_array_init"
)
run_category "Arrays" "${ARRAY_TESTS[@]}"

# Struct Tests
STRUCT_TESTS=(
    "test_structs"
    "test_unions"
    "test_nested_structs"
)
run_category "Structures & Unions" "${STRUCT_TESTS[@]}"

# Type Tests
TYPE_TESTS=(
    "test_types"
    "test_casts"
    "test_sizeof"
)
run_category "Type System" "${TYPE_TESTS[@]}"

# Edge Case Tests
EDGE_TESTS=(
    "test_edge_cases"
)
run_category "Edge Cases" "${EDGE_TESTS[@]}"

# Preprocessor Tests
PREPROC_TESTS=(
    "test_defines"
    "test_includes"
    "test_conditionals"
)
run_category "Preprocessor" "${PREPROC_TESTS[@]}"

# Expression Tests
EXPR_TESTS=(
    "test_ternary"
    "test_comma"
    "test_complex_assign"
)
run_category "Complex Expressions" "${EXPR_TESTS[@]}"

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

if [ $FAILED_TESTS -eq 0 ]; then
    if [ $SKIPPED_TESTS -eq $TOTAL_TESTS ]; then
        echo -e "${YELLOW}WARNING:${NC} All tests were skipped (no test files created yet)"
        echo "Run 'make list' to see which test files need to be created."
        exit 2
    else
        echo -e "${GREEN}SUCCESS:${NC} All tests passed!"
        exit 0
    fi
else
    echo -e "${RED}FAILURE:${NC} Some tests failed. Check $RESULTS_FILE for details."
    exit 1
fi
