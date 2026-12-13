# ND-500/ND-5000 Registers

Sources: reference manual transcription
../reference/nd500/instructions.md (ND-500 Reference Manual ND-05.009; the transcription is not kept in this repository) chapter 2 (register
block), section 6.5 (status register), section 7.4 (data in registers); opcode values
from `src/nd500-dis/nd500_instructions.h`; compiler register use from
`src/compiler/common/macdefs.h`, `src/compiler/common/mac2defs.h` and
`src/compiler/cc2/local2.c`.

## Register block

| Group | Registers | Width |
|-------|-----------|-------|
| Integer accumulators / index registers | `I1`-`I4` | 32 |
| Floating-point accumulators | `A1`-`A4` | 32 |
| Floating-point extensions | `E1`-`E4` | 32 |
| Program and data addressing | `P` (program counter), `L` (link), `B` (local base), `R` (record base) | 32 |
| Special purpose | `TOS` (top of stack), `LL` (low limit trap), `HL` (high limit trap), `THA` (trap handler address) | 32 |
| Status and trap enable | `ST`, `OTE` (own), `CTE` (child), `MTE` (mother), `TEMM` (trap enable modification mask) | 64 |
| Memory management, microprogram only | `CED`, `CAD`, `PS`, `PSTP` | - |

The 64-bit registers are addressed as two 32-bit halves: `ST1`, `OTE1`, `CTE1`, `MTE1`,
`TEMM1` are bits 0-31; `ST2`, `OTE2`, `CTE2`, `MTE2`, `TEMM2` are bits 32-63 (manual
chapter 2, "Notes on 64-bit registers"). The register numbers used by the hardware are in
manual Table 5 (chapter 2).

## Integer registers

`I1`-`I4` are named by the data type of the instruction (manual section 7.4):

| Data type | Name | Bits used |
|-----------|------|-----------|
| Bit | `BIn` | bit 0 |
| Byte | `BYn` | 7-0 |
| Halfword | `Hn` | 15-0 |
| Word | `Wn` | 31-0 |

All four names refer to the same physical register `In`. When bit, byte or halfword data
is loaded, the unused upper part of the register is filled with zeros, not sign-extended
(manual section 7.4).

The data type is part of the opcode. The `:=` (load register) rows for register 1 in
`nd500_instructions.h`:

| Written as | Opcode | Variant |
|------------|--------|---------|
| `bi1 :=` | 0xFC04 | 0 |
| `by1 :=` | 0x0004 | 1 |
| `h1 :=` | 0x0008 | 2 |
| `w1 :=` | 0x000C | 3 |
| `f1 :=` | 0x0010 | 4 |
| `d1 :=` | 0x0014 | 5 |

## Floating-point registers

`An` is named `Fn` in single-precision instructions. The pair `(An, En)` is named `Dn` in
double-precision instructions. In `Dn`, `An` holds bits 63-32 and `En` bits 31-0 (manual
section 7.4, Figure 24). Loading single-precision data into `Fn` leaves `En` unchanged
(manual section 7.4).

## Register number in the instruction

For instructions whose table entry has `R_N` (register number required), the assembler adds
`rn - 1` to the base opcode (`src/nd500-as/instrs.c:134`), so bits 1-0 of the opcode give
the register:

| Opcode | Register |
|--------|----------|
| 0x000C | `w1 :=` |
| 0x000D | `w2 :=` |
| 0x000E | `w3 :=` |
| 0x000F | `w4 :=` |

Address codes that name a register carry it in bits 1-0 of the address code byte, e.g.
REGISTER 0xD0-0xD3 = R1-R4, LOCAL post-indexed byte 0xD4-0xD7, pre-indexed word
0xFC-0xFF. Full table: [ND500_COMPLETE_REFERENCE.md](ND500_COMPLETE_REFERENCE.md#address-codes-emitted-by-the-assembler).

In nd500-as source, a register used as an operand is written `rN`. Example: `w4 := r2`
assembles to `0F D1`. Writing `w4 := w2` is a syntax error: nd500-as stops with
"Fatal: too few operands, should be 1".

## Status register (ST)

64 bits, 40 of them defined (manual section 6.5). Bit numbers from manual Table 10:

| Bit | Code | Name | Trap type |
|-----|------|------|-----------|
| 1 | PIA | Privileged instruction allowed | S |
| 2 | PD | Part done | S |
| 3 | IR | Instruction reference | S |
| 4 | PSD | Process switch disable | S |
| 5 | Z | Zero | S |
| 6 | C | Carry | S |
| 7 | S | Sign | S |
| 8 | K | Flag | S |
| 9 | O | Overflow | I |
| 11 | IVO | Invalid operation | I |
| 12 | DZ | Divide by zero | I |
| 13 | FU | Floating underflow | I |
| 14 | FO | Floating overflow | I |
| 15 | BO | BCD overflow | I |
| 16 | IOV | Illegal operand value | I |
| 17 | SIT | Single instruction trap | I |
| 18 | BT | Branch trap | I |
| 19 | CT | Call trap | I |
| 20 | BPT | Breakpoint instruction trap | I |
| 21 | ATF | Address trap fetch | I |
| 22 | ATR | Address trap read | I |
| 23 | ATW | Address trap write | I |
| 24 | AZ | Address zero access | I |
| 25 | DR | Descriptor range | I |
| 26 | IX | Illegal index | I |
| 27 | STO | Stack overflow | I |
| 28 | STU | Stack underflow | I |
| 29 | PRT | Programmed trap | I |
| 30 | DT | Disable process switch timeout | N |
| 31 | DE | Disable process switch error | N |
| 32 | XSE | Index scaling error | N |
| 33 | IIC | Illegal instruction code | N |
| 34 | IOS | Illegal operand specifier | N |
| 35 | ISE | Instruction sequence error | N |
| 36 | PV | Protect violation | N |
| 37 | THM | Trap handler missing | F |
| 38 | PGF | Page fault | F |
| 39 | PWF | Power fail | F |
| 40 | PRF | Processor fault | F |
| 41 | HWF | Hardware fault | F |

Bits 0 and 10 are reserved; bits 42-63 are reserved; bits 40 and 41 are not implemented
on the ND-5000. Trap type: S = status bit only, I = ignorable trap, N = non-ignorable
trap, F = fatal. The modifiable flag and the before/during/after timing are in Table 10.

Z, C and S have no trap condition and are used by conditional jumps. Most control and
special instructions, including the conditional jumps, leave the data status bits
unchanged; each instruction's description in the manual lists its effect on them
(manual section 6.5.1).

Bits 0-31 are `ST1` and bits 32-63 are `ST2`.

## Register use by the PCC-ND500 compiler

This is the convention of this compiler (cc2), not of the hardware:

- Register numbers 0-5 in the code generator are `r1`, `r2`, `r3`, `r4`, `b`, `r`
  (`rnames[]`, `src/compiler/cc2/local2.c:198-202`).
- `r1`-`r3` are allocatable temporaries; `r4` is not a temporary (comment: "r4 is needed
  by pc") (`rstatus[]`, `local2.c:204-208`).
- Number 4 (`b`) is the frame pointer `FP`, number 5 (`r`) the record pointer `RR`
  (`src/compiler/common/mac2defs.h`, `FP 4`, `RR 5`).
- `STKREG` and `ARGREG` are 4, i.e. `b` (`src/compiler/common/macdefs.h:72-73`).
- `NOREGVARS` is defined: the compiler puts no variables in registers
  (`macdefs.h:80`).

## See also

- [ND500_COMPLETE_REFERENCE.md](ND500_COMPLETE_REFERENCE.md) - instruction and operand encoding
- [ND500_INSTRUCTION_DECODE.md](ND500_INSTRUCTION_DECODE.md) - how nd500-dis decodes
