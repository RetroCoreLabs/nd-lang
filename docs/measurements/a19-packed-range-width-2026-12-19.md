# A19 re-checked: is PLANC-500 G's width for a negative range really too small? (2026-12-19)

Question: BUGS.md A19 says PLANC-500 G gives a range with a negative bound in a RECORD PACKED
too few bits ((-1:1) gets 1 bit, so storing 1 reads back -1). Is that G's fault, or did we
misread the instructions, or does the nd500x CPU run them wrong?

**Answer: (a) G is wrong, as A19 says.** The proof does not depend on the emulator: G's own
object code gives (-1:1) exactly one bit of storage, and one bit cannot hold three values,
whatever any instruction does with it. Every printed value in `packed-2026-10-13.md`
section 9 is what the manual's instruction descriptions give for G's code.

Sources used: G's listing and object of probe `tests/oracle/dcl/PKW01` (compiled with
`tools/oracle/planc500-oracle.sh`, output dated 2026-12-17), the ND-500 Reference Manual
ND-05.009.4 (NDInsight `Reference-Manuals/ND-05.009.4 EN ND-500 Reference Manual.md`),
nd500x at commit 98a309a (read only), our `src/planc/be-nd500/packed.inc`.

## 1. What G emits - decoded from the object bytes (PKW01.NRF)

Record t01 = BOOLEAN a01, INTEGER RANGE (-1:1) b01, BOOLEAN c01.

| Bytes (hex) | Decoded | Listing text |
|---|---|---|
| `fd dd 80 1d` | FDDD = 176735B W2 PUTBI; 80 = R.0B:S; 1D = short constant 29 = 35B | `W2 PUTBI R.0B:S,35B` (c01 := TRUE) |
| `06 3f` ... `fd de 80 1e` | BY3 := short constant 3F = -1; FDDE = W3 PUTBI R.0B:S, 1E = 36B | `BY3 := -1B; W3 PUTBI R.0B:S,36B` (-1 =: b01) |
| `fd d0 80 1e` | FDD0 = W1 GETBI R.0B:S, 36B | `W1 GETBI R.0B:S,36B` |
| `fc ad d0 1f` | FCAD = W SHA; D0 = register W1; 1F = 31 | `W SHA W1,37B` |
| `fc ad d0 21` | 21 as a six-bit short constant = 33 - 64 = -31 | `W SHA W1,-37B` |

Record t05, (-3:3):

| Bytes (hex) | Decoded |
|---|---|
| `fd f6 80 1d 02` | FDF6 = 176766B W3 PUTBF R.0B:S, bit 29 (35B), field size 2 |
| `fd e8 80 1d 02` | FDE8 = 176750B W1 GETBF R.0B:S, bit 29, field size 2 |
| `fc ad d0 1e` / `fc ad d0 22` | W SHA W1,30 / W SHA W1,-30 |

Record t26, (-1000:1000), from the listing: `H3 := 176030B; W3 PUTBF R.0B:S,25B,12B` and
`W1 GETBF R.0B:S,25B,12B` - field size 12B = 10 bits.

Short constants (address code 00-3F, the six bits are the value) are described in the manual,
page 118 (line "the value of the operand may have a length of six bits ..."), and section on
address codes ("the leftmost two bits are '00' ... the remaining six bits are the data part").
The listing text and our byte decoding agree on every instruction above.

## 2. What the manual says these instructions do (ND-05.009.4)

- **GETBI** (10.27, page 163): bit `<bit No.>` of the operand -> bit 0 of Rn (one bit, no
  width operand).
- **PUTBI** (10.28, page 164): bit 0 of Rn -> bit `<bit No.>` of the operand; other bits
  unchanged.
- **GETBF** (10.31, page 167): `<bit No.>` is the lowest bit of the field, `<field size>` the
  number of bits, both signed bytes; a field size of zero or less is an illegal operand. So the
  size is the plain width, NOT width-1. "The upper bits of the register are zero filled."
- **PUTBF** (10.32, page 168): bits 0 to size-1 of Rn -> the field.
- **SHA** (10.25, page 161): shift count is a signed byte, positive left, negative right
  (arithmetic).
- Data types (7.2.1, page 83) says GETBF/PUTBF "treat the bit fields as signed quantities" -
  this contradicts 10.31 ("zero filled"). It does not matter here: G follows every GETBF and
  GETBI with `W SHA Wn,32-w; W SHA Wn,-(32-w)`, which makes the result signed from bit w-1
  whichever reading is right.

No operand form exists in which the field size means anything other than the plain number of
bits, and no extra sign bit or range check is described.

## 3. What nd500x does

`src/cpu/instructions/BITFIELD/Getbf.c`: `(value >> bit_number) & ((1 << field_size) - 1)`,
upper bits zero - as 10.31. `Getbi.c`: `(value >> bit_number) & 1` - as 10.27. `Putbi.c`
stores `reg & 1` - as 10.28. `SHIFT/Sha.c`: signed-byte count, left for positive, arithmetic
right for negative - as 10.25. No difference from the manual found for these four.

Cross-check of the run output against the manual by hand (no emulator needed):
- (-1:1): store 1 -> bit 36B = 1 -> GETBI gives 1 -> SHA 31 / -31 gives -1. Printed: -1.
- (-1000:1000): -1000 is 176030B; its low 10 bits are 30B = 24 -> top field bit 0 -> 24.
  Printed: 24. Store 1000 = 1750B -> low 10 bits 1750B, top bit set -> 1000 - 1024 = -24.
  Printed: -24.
The printed values are exactly what the manual's instructions give for G's code, so the run
on nd500x did not distort the result.

## 4. G's width, from the code, not from a run

| Range | Bit of a | Component bits | Bit of c | SHA pair | Values the bits hold | Values the range needs |
|---|---|---|---|---|---|---|
| (-1:1) | 37B | 36B only (GETBI/PUTBI) | 35B | 31 / -31 | 2 | 3 |
| (-3:3) | 37B | 35B-36B (GETBF 35B,2) | 34B | 30 / -30 | 4 | 7 |
| (-1000:1000) | 37B | 25B-36B (GETBF 25B,12B) | - | - | 1024 | 2001 |

The following BOOLEAN sits directly below the component, so there is no hidden extra bit.
`SIZE(r01)` prints 1 (one 32-bit word) for every record in PKW01, so SIZE says nothing about
the width; the bit numbers do.

Because the number of distinct values a field of w bits can hold is 2**w whatever the
instructions do, (-1:1) in one bit and (-1000:1000) in ten bits cannot be right on any CPU.

## 5. Our own decoding

`src/planc/be-nd500/packed.inc` writes `wN getbf word,$bit,$width` (lowest bit, then plain
width) and `getbi` for one bit; the operand table in `src/planc/be-nd500/jumps_forms.inc`
gives getbf three operands (word, byte, byte). Same order and meaning as the manual and
nd500x. We do not read the instruction differently from the manual.

## Conclusion

(a) **G is wrong.** The width comes from G itself (operands 1 bit / 2 / 10 in its object
bytes, and the following BOOLEAN directly below), and the manual leaves no other reading of
those operands. Not (b): our reading of GETBI/GETBF/PUTBI/PUTBF/SHA matches the manual. Not
(c): nd500x matches the manual for these instructions, and the printed values are reproduced
by hand from the manual alone.

Not checked: a run on a real ND-500 machine (none is used); the manual's internal
contradiction about GETBF signedness (7.2.1 vs 10.31) is left open because G's SHA pair makes
it irrelevant here.
