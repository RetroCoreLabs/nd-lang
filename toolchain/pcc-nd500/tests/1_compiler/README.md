# Compiler Tests

This directory contains tests for the PCC-ND500 compiler (C → assembly compilation).

## Test Categories

| Category | Tests | Description |
|----------|-------|-------------|
| `arithmetic/` | 3 | Arithmetic operations (+, -, *, /, %, unary, ++, --) |
| `control_flow/` | 5 | if, while, for, do-while, goto |
| `functions/` | 3 | Function calls, recursion, parameters |
| `pointers/` | 3 | Pointers, pointer arithmetic, char pointers |
| `arrays/` | 3 | Arrays, multidimensional arrays, initialization |
| `structs/` | 3 | Structures, unions, nested structures |
| `types/` | 3 | Type system, casts, sizeof |
| `logic/` | 4 | Bitwise, logical, shifts, comparisons |
| `preprocessor/` | 3 | #define, #include, #if/#ifdef |
| `expressions/` | 3 | Ternary, comma operator, complex assignments |
| `edge_cases/` | 1 | Edge cases and corner conditions |

**Total:** 34 tests

## Running Tests

```bash
# Run all compiler tests
./run_tests.sh

# Or using make
make test

# Clean test artifacts
make clean
```

## Test Format

Each test is a standalone C file that should compile to assembly without errors.

Example test structure:
```c
/* test_arithmetic.c */
int main() {
    int a = 5;
    int b = 3;
    int c = a + b;
    return c;
}
```

## Expected Behavior

- ✅ **PASS**: Compiles successfully and generates non-empty assembly
- ❌ **FAIL**: Compilation fails or generates empty assembly
- ⏭️ **SKIP**: Test file not found

## Known Issues

Some tests are expected to fail due to missing features:
- `test_recursion.c` - Requires calling convention (CP-2)
- `test_char_ptr.c` - Requires byte pointer support (CP-1)

See [TODO.md](../../TODO.md) for the complete list of blockers.

## Adding New Tests

1. Create test file in appropriate category directory
2. Name it `test_<feature>.c`
3. Run `./run_tests.sh` to validate

The test runner automatically discovers all `test_*.c` files.

