# PCC-ND500 Tests

This file lists every test directory under `tests/`, what it checks, and how it is run.

## What runs automatically

- Top-level `make test` (repo root `Makefile`, target `test`) builds the toolchain and then runs
  only `make -C tests/tools test`, which runs `tests/tools/run_tests.sh`.
- CI (`.github/workflows/tests.yml`) runs `make all`, then `make test` (so again only
  `tests/tools/run_tests.sh`), then `make all` in `examples/`. Both steps have
  `continue-on-error: true`, so a test failure does not fail the CI job. CI uploads the binaries and a
  short `test-summary.md` as artifacts. It does not commit results, update badges or post on pull requests.

Everything else below is run by hand.

## Test directories

| Directory | What it checks | How to run | Run by `make test` / CI |
|-----------|----------------|------------|-------------------------|
| `tools/` | Compile or reuse a `.s`, assemble, link, and inspect with `nd500-dump` and `nd500-dis` (10 numbered test sections) | `cd tests/tools && ./run_tests.sh` (or `make test` there) | Yes |
| `1_compiler/` | 34 C files compile to a non-empty `.s` file | `cd tests/1_compiler && ./run_tests.sh` | No |
| `asm_generated/` | Hand-written ND-500 instruction tests assemble, link and can be read by `nd500-dump` | `cd tests/asm_generated && ./run_tests.sh` | No |
| `assembler/map_files/` | `nd500-as -am` map file output (8 checks) | `tests/assembler/map_files/run_tests.sh` | No |
| `assembler/stabs/` | The `.stabs`, `.stabd` and `.stabn` entries in the symbol table are big-endian like every other entry (string index, line number, value; the value of a `.stabd` is the text offset) | `tests/assembler/stabs/run_tests.sh` | No |
| `assembler/undefined_label/` | A jump to an undefined local label: without `-L` nd500-as reports `Bad expression` and exits with 1 (it crashed there before), with `-L` the label is an undefined external and the file assembles | `tests/assembler/undefined_label/run_tests.sh` | No |
| `assembler/redefined_symbol/` | A label defined twice (one in text, one in data): nd500-as prints `<name> redefined` under each source line, goes on to the end of the file and exits with 1 (it crashed on the first one before) | `tests/assembler/redefined_symbol/run_tests.sh` | No |
| `assembler/planc_inline/` | Forms the real ND-500 PLANC compiler (PLANC-500 G) takes in inline assembly give the same bytes as its object: a constant in a place that is written to (`w1 =: $5`, `w stz $6`, `w move n,$5`; assembled with a warning, the CPU traps IOS on it), `by rhole`, `ces =:`, `cas =:` | `tests/assembler/planc_inline/run_tests.sh` | No |
| `tools/sintran_tests/` | Five small `.s` files for comparing `nd500-as` output with the original SINTRAN assembler | Nothing runs them; see its README | No |

Details for each group are in [1_compiler/README.md](1_compiler/README.md),
[tools/README.md](tools/README.md), [tools/sintran_tests/README.md](tools/sintran_tests/README.md) and
[asm_generated/README.md](asm_generated/README.md).

### assembler/map_files

`tests/assembler/map_files/run_tests.sh` finds the assembler at `bin/nd500-as` relative to its own
location, assembles the files `test1_basic.s` to `test5_error.s` into `tests/assembler/map_files/work/`,
and checks:

1. `-am` creates a `.map` file with entries for `test1_basic.s`
2. a file with comments and blank lines (`test2_gaps.s`) still gets entries
3. a file that switches between `.text` and `.data` (`test3_segments.s`) gets entries
4. the addresses in the map are octal (digits 0-7 only)
5. no `.map` file is left behind when assembly fails (`test5_error.s`)
6. no `.map` file is written without `-am`
7. map lines match the pattern `filename:line -> address`
8. the map file starts with at least two `;` comment lines

It exits 0 when all 8 pass, 1 otherwise. It has no README of its own.

## tests/ top-level scripts

| File | What it does |
|------|--------------|
| `Makefile` | `make test` / `make test-all` run `run_all_tests.sh`; `make test-compiler` runs `1_compiler/run_tests.sh`; `make clean` removes all test output (every `work/` folder, reports, result files and badge JSON) |
| `run_all_tests.sh` | Runs only group 1 (`1_compiler/run_tests.sh`), counts `PASS:`/`FAIL:`/`SKIP:` lines in `1_compiler/test_results.txt`, writes `tests/TEST_RESULTS.md`, and calls `generate_badge.sh` |
| `generate_badge.sh` | Writes a shields.io endpoint JSON file (`test-badge.json`) from pass/total counts |

`TEST_RESULTS.md`, `test-badge.json` and the `test_results.txt` files are generated output and are
not tracked in git.

## Where test output goes

Every script changes into its own folder first, so it can be started from anywhere. Files it
generates go to a `work/` folder inside that test folder (never `/tmp`, never the repository
root, never next to tracked sources). `work/` is emptied when the script starts and kept
afterwards for debugging. All test output is ignored by git (`.gitignore`, `tests/.gitignore`).
`make clean` at the repository root, or in `tests/`, removes it.

## Naming rules

- Compiler tests: `tests/1_compiler/<category>/test_<feature>.c`. The generated
  `test_<feature>.s` is written to `tests/1_compiler/work/<category>/`.
- Instruction tests: `tests/asm_generated/<phase>/<class>/test_<name>.s`.
- Map file tests: `tests/assembler/map_files/test<N>_<name>.s`.

## Regenerating instruction tests with nd500-gentest

`nd500-gentest` (`src/nd500-gentest/nd500-gentest.c`) takes an instruction JSON file (made by
`nd500-opcodes -f json`) and an output directory, and writes one file per instruction class as
`<output_dir>/<class>/test_<class>.s`:

```bash
bin/nd500-opcodes -f json -o instructions.json
bin/nd500-gentest instructions.json <output_dir>
```

The files now in `tests/asm_generated/` do not have that layout and were edited by hand (several carry
`FIXME` notes that `nd500-gentest.c` never writes), so do not point `nd500-gentest` at
`tests/asm_generated/` unless those edits may be lost. See
[../docs/toolchain/tools/ND500-GENTEST.md](../docs/toolchain/tools/ND500-GENTEST.md).
