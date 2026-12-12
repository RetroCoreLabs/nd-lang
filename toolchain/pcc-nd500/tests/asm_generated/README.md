# ND-500 Instruction Test Programs

Self-checking ND-500 assembly programs, grouped in four phases. They are meant to be run on an
ND-500 emulator. Inside this repository they are only assembled, linked and inspected with
`nd500-dump` / `nd500-dis`; nothing here executes them.

Despite the directory name, the files are maintained by hand (see "Regenerating" at the end).

None of these tests are run by the top-level `make test` or by CI.

## Files

| Phase | Directory | Test files |
|-------|-----------|------------|
| 1 | `phase1_basic/move/` | `test_load_only.s`, `test_move_simple.s`, `test_move_constant.s`, `test_move_sizes.s`, `test_move_memory.s`, `test_move_register.s`, `test_move_addressing.s` |
| 1 | `phase1_basic/arithmetic/` | `test_incr_decr.s`, `test_add.s`, `test_sub.s`, `test_neg.s`, `test_abs.s`, `test_compare.s` |
| 1 | `phase1_basic/logical/` | `test_and.s`, `test_or.s`, `test_xor.s`, `test_not.s`, `test_logical_combined.s` |
| 2 | `phase2_intermediate/` | `compare/test_compare.s`, `shift/test_shift.s`, `bitfield/test_bitfield.s`, `arithmetic_extended/test_arithmetic.s` |
| 3 | `phase3_advanced/` | `branch/test_branch.s`, `stack/test_stack.s`, `call/test_call.s`, `float_math/test_float_math.s` |
| 4 | `phase4_complex/` | `string/test_string.s`, `decimal/test_decimal.s`, `io/test_io.s`, `sync/test_sync.s`, `system/test_system.s`, `control/test_control.s` |

`common/test_header.s`, `common/test_footer.s` and `common/test_macros.s` are templates; no test
file includes them.

### Phase 1: the 13 built tests

`phase1_basic/Makefile` builds `move/*.s` and `arithmetic/*.s` only, which is 13 tests:

| MOVE (7) | ARITHMETIC (6) |
|----------|----------------|
| `test_load_only` - load constants, store 999 to `result` | `test_incr_decr` - add/subtract 1 |
| `test_move_simple` - load constants 42, 0, 100 | `test_add` - addition |
| `test_move_constant` - constants of different sizes | `test_sub` - subtraction |
| `test_move_sizes` - byte / halfword / word | `test_neg` - negation |
| `test_move_memory` - load from and store to memory | `test_abs` - absolute value |
| `test_move_register` - register to register through memory | `test_compare` - comparisons |
| `test_move_addressing` - addressing modes | |

The 5 files in `logical/` are left out; the Makefile comment says they use unsupported syntax
(not verified). `run_tests.sh` does pick them up, because it assembles every `test_*.s` it finds.

### Phases 2 to 4

- `branch/test_branch.s` contains three branch tests that can reach `_error`; the other branch
  instructions are listed as `FIXME` comments.
- `compare/test_compare.s` executes a series of `comp` instructions but has no branch to
  `_error`, so it always reaches `_success`.
- `arithmetic_extended/test_arithmetic.s` executes `neg`, `+` and `-` but never compares the
  results, so it always reaches `_success`. Multiply and divide are `FIXME` comments.
- `shift/test_shift.s` and `bitfield/test_bitfield.s` have every instruction of their class
  commented out with `FIXME` notes saying they crash the assembler (not verified); what is left
  loads `w1` and `w2` and falls through to `_success`.
- `stack/test_stack.s`, `call/test_call.s`, `float_math/test_float_math.s` and all six phase 4
  files are placeholders of the same kind: they load `w1` and `w2` and fall through to
  `_success`. They test no instruction of their class.

## How a test program reports pass or fail

Each test file follows this pattern (from the `.s` sources):

```asm
.data
error_code:     .long 0
temp_storage:   .long 0

.text
_start:
    b := $temp_storage          # base register points at the data

    w1 := $1                    # test number
    ...                         # instruction under test
    w3 =: b.0                   # expected value to memory
    w2 comp b.0                 # compare result with expected value
    if >< go _error:h           # mismatch -> _error with w1 = test number

    w1 := $2                    # next test
    ...

_success:
    w1 := $0
    w1 =: error_code
    bp
    ret

_error:
    w1 =: error_code            # error_code = number of the failing test
    bp
    go _error:h                 # loop
```

So when the program stops at `bp`:

| `error_code` and `w1` | Meaning |
|-----------------------|---------|
| 0 | all tests in the file passed (stopped in `_success`) |
| N | test N failed (stopped in `_error`; `go _error:h` loops if execution continues) |

To find test N in the source, search for `w1 := $N`. `test_load_only.s` is the exception: it has no
comparisons and no `_success` label; it stores 999 to `result`, 0 to `error_code`, then `bp` and `ret`.

## Running

From `tests/asm_generated/`:

```bash
./run_tests.sh      # assemble, link and dump every test_*.s in all four phases
./validate.sh       # check the .bin files that already exist
```

`run_tests.sh` assembles each file with `nd500-as` (without `-am`), links it with `nd500-ld` to
`<name>.bin`, and runs `nd500-dump -a` on the result. The `.o` and `.bin` files go to
`work/run_tests/<phase>/<class>/` (emptied at the start of each run, kept afterwards, ignored by git). A test counts as passed when those three
steps succeed. It does not run the program. Logs go to `reports/test_run_<timestamp>.log`,
`reports/test_results_<timestamp>.txt` and `reports/failures.log`.

`validate.sh` checks every `test_*.bin`: file is not empty, `nd500-dump -a` reads it and its output
contains `.text`, `nd500-dis -x` reads it, and the disassembly contains no `invalid`. It warns (does
not fail) when a source file lacks `_start:`, `_success:` or `_error:`, or when the disassembly
shows neither `_start` nor `_error`. Its reports also go to `reports/`.

### Make targets in tests/asm_generated/Makefile

| Target | What it does |
|--------|--------------|
| `all` | `setup` + `phase1` |
| `setup` | creates `reports/` and `phase1_basic/` |
| `phase1` ... `phase4` | runs `make` in that phase directory |
| `test` | `all`, then `./run_tests.sh` |
| `test-phase1` ... `test-phase4` | builds that phase, then runs `make test` in it |
| `validate` | `test`, then `./validate.sh` |
| `coverage` | `validate`, then `./generate_coverage.sh`, which does not exist, so this target fails |
| `generate-json` | `bin/nd500-opcodes -f json -o work/instructions.json` |
| `generate-phase1` | `generate-json`, then creates `phase1_basic/{move,arithmetic,logical}` |
| `regenerate` | asks for confirmation, then runs `nd500-gentest` on the JSON into `phase1_basic/` |
| `clean` | `make clean` in each phase, removes `reports/*.log`, `reports/*.txt` and `work/` |
| `distclean` | `clean`, then **deletes the four phase directories, including the tracked `.s` sources**, `reports/` and the JSON |
| `status` | shows which tools and phase directories exist |
| `help` | prints a target list (partly out of date: it calls phases 2-4 "not implemented") |

### Make targets in each phase directory

| Target | What it does |
|--------|--------------|
| `all` (default) | `nd500-as -am` each `.s` to `.o` (writes `.map` next to it), then `nd500-ld` to `.bin` |
| `test` | `all`, then `nd500-dump -a` and the first 20 lines of `nd500-dis -x` for each `.bin` |
| `validate` | `all`, then lists which `.bin` files exist |
| `package` | `all`, then zips each test's `.s`, `.o` and `.map` into `packages/` (needs `zip`) |
| `clean` | removes `.o`, `.bin`, `.map` and `packages/` |
| `distclean` | `clean` plus the `.o` files |
| `help` | target list |

## Debugging with the .map files

The phase Makefiles assemble with `-am`, so each `<name>.o` gets a `<name>.map` in the same
directory (`src/nd500-as/pass2.c` replaces the output file's extension with `.map`). Each line has
this form (`src/nd500-as/pass2.c`, the `fprintf(mapfd, ...)` calls):

```
<source file>:<line> (<segment letter>) -> <address as 6 octal digits>  # <segment name> - <label>
```

The address is **octal** and is the address inside the object file, not in the linked `.bin`. The
phase Makefiles link without `-m`, so there is no map for the `.bin`; run `nd500-ld -m` to get one
with relocated addresses.

To go from a stop address to a source line:

1. Convert the address to octal, for example `printf '%06o\n' 26` gives `000032`.
2. Search the map for it: `grep -- '-> 000032' arithmetic/test_add.map`.
3. Open the `.s` file at that line. The nearest `w1 := $N` above it tells which test it belongs to.

## Assembler syntax notes

- Register-to-register operations assemble when the source register is written as `rN`:
  `w4 := r2`, `w2 comp r3`. The form `w4 := w2` is wrong syntax and is rejected with
  "Fatal: too few operands, should be 1". Several test files still copy through memory
  (`w3 =: b.4` then `w4 + b.4`) with comments saying the register form crashes; that comment is
  wrong for the `rN` form.
- The comments in `shift/test_shift.s` and `bitfield/test_bitfield.s` saying that shift and
  bit-field instructions crash the assembler are not verified.

For the full syntax see
[../../docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md](../../docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md).

## Regenerating

`nd500-gentest` writes one file per instruction class as `<dir>/<class>/test_<class>.s`. That
does not match the layout above, and several files here contain hand-written `FIXME` notes that
`nd500-gentest.c` never produces. Running `make regenerate` writes into `phase1_basic/`. See
[../README.md](../README.md) and
[../../docs/toolchain/tools/ND500-GENTEST.md](../../docs/toolchain/tools/ND500-GENTEST.md).
