# nd500-opcodes - ND-500 instruction table extractor

`nd500-opcodes` reads the instruction tables of the NDIX-C assembler
(`instr_tab`, `code_tab`, `oprnd_tab`, compiled from `src/nd500-as/tables.c`,
which includes `instrtab.h`, `codetab.h` and `oprndtab.h`) and writes them out
in other formats. Its main job in the build is generating the disassembler's
opcode table.

Source: `nd500-opcodes.c`. It is linked with `src/nd500-as/tables.c` and does
not change any assembler source.

## Building

```bash
cd src/nd500-opcodes
make
```

`make` copies the binary to `bin/nd500-opcodes` at the repo root.

### Use in the build

`src/nd500-dis/Makefile` generates `src/nd500-dis/nd500_instructions.h` with

```bash
echo "y" | ../../bin/nd500-opcodes -f disasm -o nd500_instructions.h
```

whenever `bin/nd500-opcodes`, `src/nd500-as/instrtab.h` or
`src/nd500-as/oprndtab.h` is newer than the header. The `echo "y"` answers the
overwrite prompt (see `-o` below). The generated header is checked in.

## Usage

```
nd500-opcodes -stat
nd500-opcodes -f <format> [-o <file>]
```

| Option | Effect |
|--------|--------|
| `-stat` | Print statistics to stdout and exit. If `-stat` appears anywhere on the command line, all other arguments are ignored |
| `-f <format>` | Output format (required unless `-stat` is given) |
| `-o <file>` | Write to `<file>` instead of stdout. If the file exists, the tool asks `Overwrite? [y/N]` on stderr and reads the answer from stdin; anything but `y`/`Y` aborts with status 1 |

With no arguments, an unknown format or an unknown argument, the usage text is
printed to stderr and the exit status is 1.

### Formats

| Format | Output |
|--------|--------|
| `text` | One line per opcode: opcode, mnemonic, function name, class, prefix mask, operand count, variant number |
| `table` | Same data as a Markdown table |
| `csv` | Columns `Opcode,Mnemonic,FunctionName,Class,Prefixes,PrefixMask,OperandCount,Variant,Operand1,Operand2,Operand3` |
| `json` | Object with `generator`, `architecture`, `totalInstructions` and an `instructions` array (fields include `opcode`, `mnemonic`, `functionName`, `class`, `prefixes`, `prefixMask`, `operandCount`, `variantNumber`, `totalVariants`, `operandTemplates`, `allowedModes`, `metadata`, `hasVariableOperands`) |
| `c` | C source with an instruction-class enum, an `Instruction` struct, forward declarations of `nd500_<name>` handler functions and a table `nd500_instructions[]` |
| `csharp` | C# partial class `Instructionset` (namespace `Emulated.HW.ND.CPU.ND500`) with an `InitializeInstructions()` method. Requires `-o` |
| `disasm` | C header `nd500_instructions.h` for `nd500-dis` (see below) |
| `stats` | Same as `-stat`, but honours `-o` |

Source: `main()` and `print_usage()` in `nd500-opcodes.c`.

Known problem in the `c` format: the array size is written with
`count_instructions()` (no register expansion) while the entries written are
expanded per register, so the declared size is smaller than the number of
initializers. Not fixed; `disasm` does not have this problem.

## What is counted

Each entry in `instr_tab` has a `variants` byte (`struct instr` in
`src/nd500-as/structs.h`): bits 2-0 give the number of data-type variants
(BI, BY, H, W, F, D), bits 7-3 the number of direct-operand-size variants.
Their product is the number of opcodes in `code_tab` for that mnemonic.
Instructions with the R_N prefix bit (bit 6 of `prefixes`) exist once per
register 1-4, as opcode + 0 to 3.

For the checked-in `src/nd500-dis/nd500_instructions.h`:

- 538 opcode variants before register expansion (`count_instructions()`,
  printed in the table's comment line)
- 1078 table entries after register expansion (`ND500_INSTRUCTION_COUNT`)
- 1048 distinct opcode values and 241 distinct mnemonic strings among those
  entries

The instruction class (ARITHMETIC, MOVE, BRANCH, ... 17 names in
`category_names[]`) and the function name (for example `:=` becomes
`AssignTo`) are assigned by tables inside `nd500-opcodes.c`
(`categorize_instruction()`, `mnemonic_mapping[]`), not taken from the
assembler.

## The `disasm` table

Each entry is

```c
{ opcode, mnemonic, prefixes, operands, variants, direct_operand_mask, has_variable_operands }
```

- `operands` is the fixed operand count: operand templates up to (not
  including) the first one with the O_REP bit (0x80000).
- `variants` is the index into the mnemonic's `code_tab` entries.
- `direct_operand_mask` has bit N set when fixed operand N's template has the
  O_DIR bit (0x20000). Only the first 3 operands are checked.
- `has_variable_operands` is 1 when the last operand template has O_REP.

## Direct operands

Most operands start with an address code byte that selects the addressing
mode, followed by an optional data part. A direct operand has no address code:
its bytes follow the opcode as they are. In the assembler this is the O_DIR
bit (0x20000) in the operand template (`src/nd500-as/literals.h`).

Templates with O_DIR in `src/nd500-as/oprndtab.h`:

| Instructions | First operand template | Meaning |
|--------------|------------------------|---------|
| `go` | `O_DISP + O_DIR + O_BS + O_HS + O_WS` | Displacement, byte, halfword or word |
| `if=go`, `if><go`, `if>go`, `if<go`, `if>=go`, `if<=go`, `ifkgo`, `if-kgo`, `if>>go`, `if>>=go`, `if<<go`, `if<<=go`, `ifstgo`, `if-stgo`, `loopi`, `loopd`, `loop` | `O_DISP + O_DIR + O_BS + O_HS` | Displacement, byte or halfword |
| `call`, `init`, `entm`, `entf`, `entfn` | `O_DIR + O_WS` | 4-byte value |

Each displacement size is a separate opcode (the direct-operand-size variants
in bits 7-3 of `variants`).

`sregbl`, `lregbl`, `scntxt`, `lcntxt`, `wphs` and `rphs` use `O_ALL`
(0x3ffe0), which includes the O_DIR bit, so the `disasm` table also marks
their first operand as direct. Whether these instructions really take a
direct operand has not been checked against the ND-500 manual.

### CALL, CALLG and POLY

These three take a variable number of operands: their last template has
O_REP, so `has_variable_operands` is 1 and the fixed operand count is 2.
Only CALL has a direct first operand:

| Instruction | Opcode | Operand templates (`oprndtab.h`) | `direct_operand_mask` |
|-------------|--------|----------------------------------|-----------------------|
| `call` | 0x00C3 | `O_DIR + O_WS`, `O_CON + O_BS`, `O_REP + O_ADDR + O_DES + O_WS` | 0x01 |
| `callg` | 0x00B5 | `O_GEN + O_WS`, `O_CON + O_BS`, `O_REP + O_ADDR + O_DES + O_WS` | 0x00 |
| `poly` | 0xFCE0-0xFCE3 (F), 0xFCE4-0xFCE7 (D) | `O_GEN`, `O_CON + O_BS`, `O_REP + O_GEN` | 0x00 |

Opcodes from `src/nd500-dis/nd500_instructions.h` (`poly` lines 586-593,
`callg` line 752, `call` line 753). For `poly` the register number 1-4 is
added to the base opcode.

## Opcodes shared between data types (W = F aliases)

For LADDR, RLADDR and BLADDR the F (float) form has the same opcode as the W
(word) form. The ND-500 manual (`docs/reference/nd500/instructions.md`,
sections 15.4-15.6) lists the same code for both, and says of LADDR: "Fn is
equivalent to Wn, but may improve readability."

| Instruction | W and F opcode |
|-------------|----------------|
| LADDR | 0xFD3C + (n-1), n = register 1-4 |
| RLADDR | 0x00BE |
| BLADDR | 0xFD63 |

In `nd500_instructions.h` these appear twice, once as variant 3 (W) and once
as variant 4 (F) (lines 901-908, 916-917, 922-923). A binary cannot tell the
two apart.

How the formats treat them:

- `csharp` keeps the first entry for each opcode value and skips later ones.
  When the skipped entry has the same mnemonic and is variant 4 after
  variant 3, it prints `INFO: ... F variant is alias of W` to stderr;
  otherwise it prints `DUPLICATE OPCODE`.
- `stats` / `-stat` reports W=F aliases separately from other duplicates.
- `disasm`, `text`, `table`, `csv`, `json` and `c` write every entry,
  duplicates included.

The same table has further repeated opcode values that are not W/F pairs:
`clr` (0x0084-0x0087 for variants 0-3), `neg` (0x0094-0x0097, variants 3 and
4), `abs` (0xFF0C-0xFF0F, variants 3 and 4) and `wdus` (0xFED0-0xFED3,
variants 1 and 2). `-stat` counts these as "source table duplicates"; they
come from `code_tab` in the assembler and have not been checked against the
manual.

## See also

- [../nd500-dis/README.md](../nd500-dis/README.md) - the disassembler that uses the `disasm` table
- ../../docs/reference/nd500/instructions.md (ND-500 Reference Manual ND-05.009; the transcription is not kept in this repository) - ND-500 instruction reference
