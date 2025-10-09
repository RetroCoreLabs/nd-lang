# Makefile for PCC-ND500 Test Suite
# Test framework for validating compiler features

# Compiler paths
CC = ../src/cc
CPP = ../src/cpp
CC1 = ../src/cc1
CC2 = ../src/cc2

# Compiler flags
# Use -B to tell cc where to find passes (cpp, cc1, cc2)
# The -B flag expects a directory, and cc appends the pass names
CFLAGS = -B../src/
CFLAGS_QUIET = -B../src/

# Test categories
ARITHMETIC_TESTS = test_arithmetic test_unary test_increment
LOGIC_TESTS = test_bitwise test_logical test_shifts
COMPARISON_TESTS = test_comparisons
CONTROL_TESTS = test_if test_while test_for test_do_while test_goto
FUNCTION_TESTS = test_functions test_recursion test_params
POINTER_TESTS = test_pointers test_pointer_arith test_char_ptr
ARRAY_TESTS = test_arrays test_multidim_arrays test_array_init
STRUCT_TESTS = test_structs test_unions test_nested_structs
TYPE_TESTS = test_types test_casts test_sizeof
EDGE_TESTS = test_edge_cases
PREPROC_TESTS = test_defines test_includes test_conditionals
EXPR_TESTS = test_ternary test_comma test_complex_assign

# All tests
ALL_TESTS = $(ARITHMETIC_TESTS) $(LOGIC_TESTS) $(COMPARISON_TESTS) \
            $(CONTROL_TESTS) $(FUNCTION_TESTS) $(POINTER_TESTS) \
            $(ARRAY_TESTS) $(STRUCT_TESTS) $(TYPE_TESTS) $(EDGE_TESTS) \
            $(PREPROC_TESTS) $(EXPR_TESTS)

# Assembly output files
ASM_FILES = $(addsuffix .s, $(ALL_TESTS))

# Intermediate files (preprocessed and pass1 output)
I_FILES = $(addsuffix .i, $(ALL_TESTS))
IC_FILES = $(addsuffix .ic, $(ALL_TESTS))

.PHONY: all clean test help list categories update-readme

# Default target: compile all tests to assembly
all: $(ASM_FILES)
	@echo "==================================="
	@echo "All tests compiled successfully!"
	@echo "==================================="
	@echo "Total tests: $(words $(ALL_TESTS))"
	@echo ""
	@echo "To run tests: make test"
	@echo "To see test list: make list"

# Pattern rule: compile .c to .s (assembly)
%.s: %.c
	@echo "Compiling $< to $@..."
	$(CC) $(CFLAGS_QUIET) -S $< -o $@
	@echo "  [OK] $@ generated"

# Verbose compilation (preserves intermediate files)
%.s.verbose: %.c
	@echo "Compiling $< (verbose, preserving intermediates)..."
	$(CC) $(CFLAGS) -S $< -o $(basename $<).s

# Clean all generated files
clean:
	@echo "Cleaning test artifacts..."
	rm -f $(ASM_FILES) $(I_FILES) $(IC_FILES)
	rm -f *.o *.out *.tmp
	rm -f test_results.txt
	@echo "Clean complete."

# Run test suite (compile all and validate)
test: clean all
	@echo ""
	@echo "==================================="
	@echo "Running Test Suite"
	@echo "==================================="
	@./run_tests.sh
	@echo ""
	@echo "Updating README.md with test results..."
	@./update_readme_results.sh || true

# Show help
help:
	@echo "PCC-ND500 Test Suite Makefile"
	@echo "=============================="
	@echo ""
	@echo "Targets:"
	@echo "  make all          - Compile all tests to assembly (default)"
	@echo "  make test         - Run full test suite with validation + update README"
	@echo "  make clean        - Remove all generated files"
	@echo "  make list         - List all test files"
	@echo "  make categories   - Show test categories"
	@echo "  make update-readme - Update root README.md with latest test results"
	@echo "  make help         - Show this help message"
	@echo ""
	@echo "Compile individual test:"
	@echo "  make test_arithmetic.s"
	@echo ""
	@echo "Verbose compile (preserve intermediates):"
	@echo "  make test_arithmetic.s.verbose"
	@echo ""
	@echo "Test Categories:"
	@echo "  make arithmetic - Compile arithmetic tests only"
	@echo "  make control    - Compile control flow tests only"
	@echo "  make pointers   - Compile pointer tests only"
	@echo "  (see 'make categories' for all)"

# List all test files
list:
	@echo "All test files ($(words $(ALL_TESTS)) total):"
	@echo "$(ALL_TESTS)" | tr ' ' '\n' | nl

# Show test categories
categories:
	@echo "Test Categories:"
	@echo ""
	@echo "Arithmetic ($(words $(ARITHMETIC_TESTS))):"
	@echo "  $(ARITHMETIC_TESTS)"
	@echo ""
	@echo "Logic ($(words $(LOGIC_TESTS))):"
	@echo "  $(LOGIC_TESTS)"
	@echo ""
	@echo "Comparisons ($(words $(COMPARISON_TESTS))):"
	@echo "  $(COMPARISON_TESTS)"
	@echo ""
	@echo "Control Flow ($(words $(CONTROL_TESTS))):"
	@echo "  $(CONTROL_TESTS)"
	@echo ""
	@echo "Functions ($(words $(FUNCTION_TESTS))):"
	@echo "  $(FUNCTION_TESTS)"
	@echo ""
	@echo "Pointers ($(words $(POINTER_TESTS))):"
	@echo "  $(POINTER_TESTS)"
	@echo ""
	@echo "Arrays ($(words $(ARRAY_TESTS))):"
	@echo "  $(ARRAY_TESTS)"
	@echo ""
	@echo "Structs ($(words $(STRUCT_TESTS))):"
	@echo "  $(STRUCT_TESTS)"
	@echo ""
	@echo "Types ($(words $(TYPE_TESTS))):"
	@echo "  $(TYPE_TESTS)"
	@echo ""
	@echo "Edge Cases ($(words $(EDGE_TESTS))):"
	@echo "  $(EDGE_TESTS)"
	@echo ""
	@echo "Preprocessor ($(words $(PREPROC_TESTS))):"
	@echo "  $(PREPROC_TESTS)"
	@echo ""
	@echo "Expressions ($(words $(EXPR_TESTS))):"
	@echo "  $(EXPR_TESTS)"

# Category-specific targets
arithmetic: $(addsuffix .s, $(ARITHMETIC_TESTS))
	@echo "Arithmetic tests compiled successfully."

logic: $(addsuffix .s, $(LOGIC_TESTS))
	@echo "Logic tests compiled successfully."

control: $(addsuffix .s, $(CONTROL_TESTS))
	@echo "Control flow tests compiled successfully."

functions: $(addsuffix .s, $(FUNCTION_TESTS))
	@echo "Function tests compiled successfully."

pointers: $(addsuffix .s, $(POINTER_TESTS))
	@echo "Pointer tests compiled successfully."

arrays: $(addsuffix .s, $(ARRAY_TESTS))
	@echo "Array tests compiled successfully."

structs: $(addsuffix .s, $(STRUCT_TESTS))
	@echo "Struct tests compiled successfully."

types: $(addsuffix .s, $(TYPE_TESTS))
	@echo "Type tests compiled successfully."

preprocessor: $(addsuffix .s, $(PREPROC_TESTS))
	@echo "Preprocessor tests compiled successfully."

# Update README with latest test results
update-readme:
	@./update_readme_results.sh
