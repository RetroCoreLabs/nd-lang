# Tool Tests

`run_tests.sh` in this directory is the only test that the top-level `make test` runs (repo root
`Makefile`, target `test`: `$(MAKE) -C tests/tools test`). CI runs it the same way.

## Running

```bash
cd tests/tools
./run_tests.sh      # or: make test
make clean          # removes work/
```

Output files go to `tests/tools/work/run_tests/` (emptied at the start of each run, kept
afterwards, ignored by git). The script exits 0 when every check
passed and 1 otherwise. It starts with `set -e`, so a command that fails outside an `if` stops the
script early.

## Tools used

| Variable in `run_tests.sh` | Binary |
|----------------------------|--------|
| `CC` | `bin/nd500-cc` |
| `AS` | `bin/nd500-as` |
| `LD` | `bin/nd500-ld` |
| `AOUTDUMP` | `bin/nd500-dump` |
| `DISASM` | `bin/nd500-dis` |

## The 10 test sections

Names as printed by the `test_header` lines in `run_tests.sh`:

| # | Name | What is checked |
|---|------|-----------------|
| 1 | Prepare Assembly Source | `nd500-cc -S test_simple.c`; if that fails, copy `../1_compiler/test_arithmetic.s` or `../1_compiler/arithmetic/test_arithmetic.s` instead (these exist only after the compiler tests have run). Then: the `.s` contains an ND-500 instruction line and a `.text` directive |
| 2 | Assemble to Object File | `nd500-as` writes `test_simple.o`; `nd500-dump -h` shows magic `0x0109`; text size is greater than 0 |
| 3 | aoutdump - Check Header | `nd500-dump -h` output contains `Magic number ... IMAGIC` and a non-zero `Text size` |
| 4 | aoutdump - Check Symbols | `nd500-dump -s` lists `_add`, `_subtract` and `_main`, and `_add` has type `TEXT\|EXT` |
| 5 | aoutdump - Check Relocations | `nd500-dump -r` output contains `Text Relocations` with a count |
| 6 | Disassembler - Correctness Validation | `w move $8,b.16` assembled and disassembled with `nd500-dis -d -s 0` comes back as `move ... $8 ... b.16` |
| 7 | Link Object File | `nd500-ld test_simple.o` writes an executable whose header `nd500-dump -h` can read. A link error that mentions an undefined `_end`/`start`, "too small" or "old format" is also counted as a pass |
| 8 | Disassembler - ret instruction | `ret` assembled and disassembled comes back as `ret` |
| 9 | Tool Error Handling | `nd500-dump` and `nd500-dis` exit non-zero for a missing file |
| 10 | Tool Output Format | `nd500-dump -h` prints `=== A.OUT HEADER ===`; the first line of `nd500-dis` output starts with `;` |

Test 1 notes that the compiler ignores `-o` together with `-S` and writes `test_simple.s` in the
current directory; the script runs the compiler inside `work/run_tests/`.

## Other files in this directory

None of these are run by `make test`.

| File | What it is |
|------|------------|
| `test_simple.c` | K&R C input for test 1 (`add`, `subtract`, `multiply`, `divide`, `main`) |
| `test_operand_bytes.s` | Addressing-mode samples for `test_assembler_operands.sh` |
| `test_assembler_operands.sh` | Takes an object file made by another ND-500 assembler and compares its bytes with `nd500-as` output for `test_operand_bytes.s` |
| `test_disasm_validation.sh` | Assembles small `.s` snippets in `work/test_disasm_validation/` and checks that `nd500-dis` gives the same instruction back |
| `test_disassembler.sh` | Older disassembler demo; it calls `bin/as` and `bin/aoutdump`, and `bin/aoutdump` is not built any more |
| `test_gentest.sh` | Runs `nd500-gentest` on an instruction JSON file given as the first argument (without one it looks for a fixed path outside the repo), then assembles the output. It passes `test_all_instructions.s` as the second argument, which `nd500-gentest` now treats as an output directory, so the script is out of date |
| `sintran_tests/` | Five `.s` files for comparison with the original SINTRAN assembler, see [sintran_tests/README.md](sintran_tests/README.md) |

## Adding a test

Add a section to `run_tests.sh` that starts with `test_header "Test N: Description"` and calls
`pass "<text>"` or `fail "<text>" [expected] [got]` for each check.
