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
- a `.data` section with `test_var_0` to `test_var_3` and `error_code`
- a `.text` section starting at label `_start` with `b := $_start`
- the generated instructions (see below)
- a `_success` block (`w1 := $0`, `bp`, `ret`) and an `_error` block
  (`w1 =: error_code`, `bp`, `ret`)
- a final comment `# Total <CLASS> instructions: <n>`

### Instructions in MOVE, ARITHMETIC and LOGICAL

These classes get a self-checking test block per instruction
(`generate_test_block()`):

1. `w1` is set to the test number, `w2` to 42, `w3` to 10, `w4` to 0, and
   `b.4` to 42.
2. The instruction is executed. The value is moved through memory
   (`w2 =: b.8`, `w4 := b.8`) instead of with a register-to-register move.
   For ARITHMETIC and LOGICAL the line `w4 <mnemonic> w3` follows.
3. `w3` is loaded with the expected value from `calculate_expected()`,
   then `w4 comp w3` and `if <> go _error`.

On a mismatch execution reaches `_error` with the test number in `w1`,
stores it in `error_code` and stops at `bp`. If every test passes, it
reaches `_success` and stops at `bp` with `w1` = 0.

### Instructions in all other classes

One line per instruction (`generate_instruction()`), no result check:

- The data-type prefix is the first of w, h, by, bi, f, d that the
  instruction allows; if it has the R_N prefix, register number 1 is used.
- For BRANCH and CALL a label `L<n>:` is written before the instruction and
  the first operand is the same label with `:h`.
- Other operands are chosen from the allowed addressing modes
  (`generate_operand()`). If the instruction's `metadata` contains both
  `Destination` and `Write`, its operands prefer, in order, `b.<n>`,
  `r.<n>`, `test_var_<n>`, `test_var_<n>,w<r>`, `w<r>`. Otherwise they
  prefer `w<r>`, then a constant, then the memory forms.
- Constants depend on the class: ARITHMETIC 10, 5, 2, 3; LOGICAL 0xFF, 0x0F,
  0xAA, 0x55; SHIFT 1, 2, 4, 8; COMPARE 100, 50, 0, -10; other instructions
  with an F or D prefix a float such as `$1.5`; everything else 10, 20,
  30, ...
- A comment describing the expected effect follows each line.

## Limits

- Only the first operand of a BRANCH or CALL instruction is a label; the
  generator does not know about direct operands or variable operand lists
  (CALL, CALLG, POLY), so those lines may not assemble.
- Whether every generated file assembles with `nd500-as` has not been
  checked for this document.
- The generated comments contain the non-ASCII character U+2192 (right
  arrow) in some lines.

## See also

- [../../../src/nd500-opcodes/README.md](../../../src/nd500-opcodes/README.md) - produces the JSON input
- [../../development/ASM-GEN-RULES.md](../../development/ASM-GEN-RULES.md) - assembly syntax rules for generated code
- [../../../src/nd500-gentest/README.md](../../../src/nd500-gentest/README.md) - source notes
