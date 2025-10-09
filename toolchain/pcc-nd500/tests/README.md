# PCC-ND500 Test Suite

This directory contains a comprehensive test suite for validating the PCC-ND500 compiler functionality.

## Test Organization

Tests are organized by feature category:

### Arithmetic Operations (3 tests)
- `test_arithmetic.c` - Basic arithmetic: +, -, *, /, %
- `test_unary.c` - Unary operators: -, +, !
- `test_increment.c` - Increment/decrement: ++, --

### Logical & Bitwise Operations (3 tests)
- `test_bitwise.c` - Bitwise operators: &, |, ^, ~
- `test_logical.c` - Logical operators: &&, ||, !
- `test_shifts.c` - Shift operators: <<, >>

### Comparison Operations (1 test)
- `test_comparisons.c` - Comparison operators: ==, !=, <, >, <=, >=

### Control Flow (5 tests)
- `test_if.c` - If-else statements, nested conditions
- `test_while.c` - While loops, break, continue
- `test_for.c` - For loops, break, continue
- `test_do_while.c` - Do-while loops
- `test_goto.c` - Goto statements and labels

### Functions (3 tests)
- `test_functions.c` - Function definitions, calls, return values
- `test_recursion.c` - Recursive functions (factorial, fibonacci, etc.)
- `test_params.c` - Parameter passing, multiple parameters

**NOTE**: Function tests may have issues until **CP-2** (Calling Convention) is complete.

### Pointers (3 tests)
- `test_pointers.c` - Pointer basics: address-of, dereference
- `test_pointer_arith.c` - Pointer arithmetic: +, -, difference
- `test_char_ptr.c` - **Character/byte pointers (BLOCKED by CP-1)**

**NOTE**: `test_char_ptr.c` will likely fail until **CP-1** (Byte Pointer Implementation) is complete. ND-100 uses 17-bit byte pointers that require special handling.

### Arrays (3 tests)
- `test_arrays.c` - Array declarations, indexing, loops
- `test_multidim_arrays.c` - 2D and 3D arrays
- `test_array_init.c` - Array initialization with initializer lists

### Structures & Unions (3 tests)
- `test_structs.c` - Structure operations, member access
- `test_unions.c` - Union operations, memory overlay
- `test_nested_structs.c` - Nested structures, complex member access

### Type System (3 tests)
- `test_types.c` - Basic types: int, char, short, long, unsigned
- `test_casts.c` - Type casting and conversions
- `test_sizeof.c` - sizeof operator

### Edge Cases (1 test)
- `test_edge_cases.c` - Boundary conditions, overflow, special cases

### Preprocessor (3 tests)
- `test_defines.c` - Macro definitions, function-like macros
- `test_includes.c` - File inclusion, include guards
- `test_conditionals.c` - Conditional compilation: #ifdef, #if, #elif

### Complex Expressions (3 tests)
- `test_ternary.c` - Ternary operator: ?:
- `test_comma.c` - Comma operator: sequencing
- `test_complex_assign.c` - Compound assignments: +=, -=, *=, etc.

## Total: 37 test files

## Running Tests

### Build and run all tests:
```bash
cd tests
make test
```

**Note**: Running `make test` automatically updates the root README.md with the latest test results, including pass/fail counts and a status badge.

### Build all tests (without running):
```bash
make all
```

### Compile a single test:
```bash
make test_arithmetic.s
```

### Verbose compilation (preserve intermediate files):
```bash
make test_arithmetic.s.verbose
```

### Build tests by category:
```bash
make arithmetic     # Arithmetic tests only
make control        # Control flow tests only
make pointers       # Pointer tests only
make functions      # Function tests only
# etc.
```

### Clean generated files:
```bash
make clean
```

### Show all available tests:
```bash
make list
```

### Show test categories:
```bash
make categories
```

### Update README with test results:
```bash
make update-readme   # Manually update root README.md with latest results
```

### Help:
```bash
make help
```

## Test Output

Tests compile to ND-500 assembly (`.s` files). The test runner script (`run_tests.sh`) will:

1. Compile each test to assembly
2. Check for compilation errors
3. Report pass/fail status
4. Generate a summary report in `test_results.txt`

## Test Status

| Status | Description |
|--------|-------------|
| ✅ PASS | Test compiled successfully |
| ❌ FAIL | Test failed to compile |
| ⚠️ SKIP | Test not yet created |

## Known Blockers

Some tests are expected to fail until critical features are implemented:

1. **CP-1: Byte Pointer Implementation** - Blocks `test_char_ptr.c`
   - ND-100 uses 17-bit byte pointers (16-bit word + 1-bit byte offset)
   - Requires normalization in `local2.c` and templates in `table.c`

2. **CP-2: Calling Convention** - May affect function tests
   - Function parameter passing needs to be finalized
   - Affects `test_functions.c`, `test_recursion.c`, `test_params.c`

3. **CP-3: Linker** - Blocks multi-file tests (future work)
   - Currently only single-file compilation is tested

## Test Coverage

This test suite covers the requirements outlined in `TODO.md`:

- **Phase 1 (P1.1 - P1.10)**: Core language features
- **Phase 2 (P2.1 - P2.5)**: Advanced features and preprocessor
- **Phase 4 (P4.1)**: Unit test suite

## Continuous Testing

As the compiler is developed:

1. Run `make test` frequently to catch regressions
2. Update test files when new features are added
3. Mark tests as expected failures if blocked by known issues
4. Celebrate when blocked tests start passing! 🎉

## Adding New Tests

To add a new test:

1. Create `test_<feature>.c` in this directory
2. Add the test name to the appropriate category in `Makefile`
3. Add the test to the corresponding array in `run_tests.sh`
4. Run `make test` to verify it works

## Test Philosophy

- **K&R C Syntax**: All tests use K&R C (pre-ANSI) syntax
- **Self-contained**: Each test is a complete, standalone program
- **Documented**: Each test has comments explaining what it tests
- **Incremental**: Tests start simple and build in complexity
- **Practical**: Tests reflect real-world code patterns

## References

- See `../TODO.md` for overall project roadmap
- See the old project notes for compiler architecture details
- See `../docs/` for technical documentation

---

**Created**: 2025-10-09
**Purpose**: Validate PCC-ND500 compiler functionality
**Target**: ND-500/ND-100 minicomputer architecture
