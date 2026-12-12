# nd500-gentest - ND-500 assembly test generator

`nd500-gentest` reads the instruction list written by `nd500-opcodes -f json`
and writes one assembly file per instruction class, with an operand list
chosen for every instruction. The files are meant as input for testing the
assembler, the disassembler and the nd500x emulator.

Source: `src/nd500-gentest/nd500-gentest.c`.

## Usage

```
nd500-gentest <input.json> [output_dir]
```

| Argument | Meaning |
|----------|---------|
| `input.json` | Instruction list from `nd500-opcodes -f json` |
| `output_dir` | Where to write the files. Default: current directory |

Any other number of arguments prints the usage text to stderr and exits
with status 1. Progress, and the instruction count of each non-empty class,
are printed to stderr.

```bash
bin/nd500-opcodes -f json -o instructions.json
bin/nd500-gentest instructions.json out
```

## Input

The JSON is read line by line, not with a JSON parser. An instruction starts
at a line containing `"opcode":` and ends at the next line containing `}`.
From each instruction the fields `opcode`, `mnemonic`, `class`, `prefixes`,
`operandCount`, `allowedModes` and `metadata` are used. This matches the
layout `nd500-opcodes -f json` writes; other JSON layouts will not parse.

## Output

For each of the 17 class names (`class_names[]` in the source: ARITHMETIC,
BITFIELD, BRANCH, CALL, COMPARE, CONTROL, DECIMAL, FLOAT_MATH, IO, LOGICAL,
MOVE, SHIFT, STACK, STRING, SYNC, SYSTEM, UNKNOWN) it creates a subdirectory
and one file:

```
<output_dir>/arithmetic/test_arithmetic.s
<output_dir>/bitfield/test_bitfield.s
...
<output_dir>/unknown/test_unknown.s
```

All 17 files are written, including classes with no instructions. The class
of each instruction comes from the `class` field of the JSON, which
`nd500-opcodes` assigns.

### File layout

Each file has:

- a `#` comment header
- a `.data` section with `test_var_0` to `test_var_3`, `error_code` and
  `local_area: .space 32`
- a `.text` section starting at label `_start` with `b := $local_area`, so
  `b.<n>` operands address `local_area`
- the self-checking test blocks (MOVE, ARITHMETIC and LOGICAL only)
- a `_success` block (`w1 := $0`, `bp`, `ret`) and an `_error` block
  (`w1 =: error_code`, `bp`, `ret`)
- a `_coverage:` label after `_error`, followed by one line per remaining
  instruction. These lines are assembled but never executed.
- a final comment `# Total <CLASS> instructions: <n> (self-checked: <m>)`

Execution runs from `_start` through the test blocks to `_success`, or to
`_error` on the first failed check.

### Self-checking test blocks

Written by `generate_test_block()` for these mnemonics, when the instruction
allows the `w` data type (`is_testable()`): MOVE `:=`, `=:`, `move`, `clr`;
ARITHMETIC `+`, `-`, `*`, `/`, `neg`, `abs`, `incr`, `decr`; LOGICAL `and`,
`or`, `xor`, `inv`.

1. `w1` is set to the test number (1, 2, 3, ... per file), `w2` to 42, `w3`
   to 10, `w4` to 0, and `b.4` to 42.
2. The instruction is executed, for example `w4 + r3`, `w4 neg`,
   `w incr b.8`. A register used as a source operand is written `rN`.
3. `w3` is loaded with the expected value from `calculate_expected()`,
   then `w4 comp r3` and `if >< go _error`.

On a mismatch execution reaches `_error` with the test number in `w1`,
stores it in `error_code` and stops at `bp`. If every test passes, it
reaches `_success` and stops at `bp` with `w1` = 0.

### Coverage-only lines

Every other instruction gets one line after `_coverage:`
(`generate_instruction()`), with no result check:

- Operands are chosen from the instruction's operand templates (the
  `operandTemplates` array in the JSON, taken from the assembler's own
  tables). Registers are written `rN`.
- The data-type prefix is the first of w, h, by, bi, f, d that the
  instruction allows; if it has a register number, register 1 is used.
- For branch and call instructions the target is a label `L<n>` placed
  right after the instruction. `jumpg`, `callg` and `jumps` read their
  operand and jump to its value, so their target is written as a constant,
  `$L<n>`.
- `call` and `callg` (variable argument list) get the count `$0` and no
  arguments. `poly` gets degree `$1` followed by two coefficients.
- A comment describing the instruction follows each line.

## Limits

- Only the `w` data type and register 1 are generated. The JSON rows for
  the other data types and registers 2-4 produce identical lines.
- The coverage-only lines are assembled, not run: many of them jump,
  return, need privileged mode or need operands set up first.
- On 29-SEP-2026 all 17 generated files assembled with `nd500-as` and
  linked with `nd500-ld` without errors.

## See also

- [../../../src/nd500-opcodes/README.md](../../../src/nd500-opcodes/README.md) - produces the JSON input
- [../../development/ASM-GEN-RULES.md](../../development/ASM-GEN-RULES.md) - assembly syntax rules for generated code
- [../../../src/nd500-gentest/README.md](../../../src/nd500-gentest/README.md) - source notes
