# Compiler Tests

C source files that the compiler must turn into ND-500 assembly.

## What a pass means

`run_tests.sh` runs the compiler with `-S` on each file. A test **passes** when the compiler exits
with status 0 and the `.s` file it writes exists and is not empty. The generated code is not
checked, assembled or run, so a pass does not mean the output is correct.

A test **fails** when the compiler exits non-zero or the `.s` file is empty. The first 3 lines of the
compiler's error output are written to `test_results.txt`.

## Test categories

| Category | Files | Contents |
|----------|-------|----------|
| `arithmetic/` | 3 | `test_arithmetic.c`, `test_increment.c`, `test_unary.c` |
| `arrays/` | 3 | `test_array_init.c`, `test_arrays.c`, `test_multidim_arrays.c` |
| `control_flow/` | 5 | `test_do_while.c`, `test_for.c`, `test_goto.c`, `test_if.c`, `test_while.c` |
| `edge_cases/` | 1 | `test_edge_cases.c` |
| `expressions/` | 3 | `test_comma.c`, `test_complex_assign.c`, `test_ternary.c` |
| `functions/` | 3 | `test_functions.c`, `test_params.c`, `test_recursion.c` |
| `logic/` | 4 | `test_bitwise.c`, `test_comparisons.c`, `test_logical.c`, `test_shifts.c` |
| `pointers/` | 3 | `test_char_ptr.c`, `test_pointer_arith.c`, `test_pointers.c` |
| `preprocessor/` | 3 | `test_conditionals.c`, `test_defines.c`, `test_includes.c` |
| `structs/` | 3 | `test_nested_structs.c`, `test_structs.c`, `test_unions.c` |
| `types/` | 3 | `test_casts.c`, `test_sizeof.c`, `test_types.c` |

Total: 34 files.

## Running

```bash
cd tests/1_compiler
./run_tests.sh      # or: make test
make clean          # deletes *.s, *.o and test_results.txt under this directory
```

These tests are not run by the top-level `make test` or by CI. `make -C tests test` runs them
through `tests/run_all_tests.sh`.

The script uses the compiler at `bin/cc` (`COMPILER="$BIN_DIR/cc"` in `run_tests.sh`). The build
installs the driver as `bin/nd500-cc` and no Makefile creates `bin/cc`, so on a fresh checkout create
the link first:

```bash
ln -s nd500-cc bin/cc
```

Results are printed and written to `test_results.txt` (one `PASS:`, `FAIL:` or `SKIP:` line per test,
then a summary). Exit status: 0 when nothing failed, 1 when any test failed, 2 when every test was
skipped.

## Adding a test

The list of category directories is fixed in `run_tests.sh` (the `run_category` lines). Inside each
listed directory the script picks up every `test_*.c` file. So:

1. Put the new file in one of the existing category directories and name it `test_<feature>.c`.
2. For a new category directory, also add a `run_category "<dir>" "<title>"` line to `run_tests.sh`,
   otherwise the directory is ignored.
