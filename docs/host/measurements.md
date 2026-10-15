# What was measured for the host path - 2026-10-12

Probes are in `tests/host/probes` (`.PLNC`, with `.diag` and `.out` from
`tools/oracle/run-probes.sh`: real PLANC-500 G, real ND Linker B01, real `PLANC-LIB`, run under
nd500x). "ND5 n" is a line of the ND-500 Reference Manual ND-05.009.4. A fact marked
**emulator only** has no line of a manual behind it.

## 1. Integer arithmetic at its edges (HST01 - HST04)

| Case | Result | Backed by |
|---|---|---|
| `x / 0`, x < 0 | the lowest value of the size: -2147483648, -32768, -128 | ND5 2049 |
| `x / 0`, x > 0 | the largest value: 2147483647, 32767, 127 | ND5 2049 |
| `0 / 0` | 0 | ND5 2049 |
| `x MOD 0` | 0, every size | **emulator only** |
| lowest `/ -1` | the lowest value again | ND5 5862, 2043 |
| lowest `MOD -1` | 0 | - |
| `-` and `ABS` of the lowest value | the lowest value | ND5 4758 |
| `-7 / 2`, `-7 MOD 2`, `7 / -2`, `7 MOD -2` | -3, -1, -3, 1 | ND5 5862 |
| byte range `200 / 0` (`UDIV`) | every bit set, prints -1; `MOD` gives 0 | ND5 2049; remainder **emulator only** |
| `SHIFT` by a count of the size in bits or more, either way | the value is not changed | **emulator only** (ND5 5170: a trap condition) |
| `SHIFT` count | only its low byte, with sign: 255 is -1, 256 is 0, 257 is 1 | ND5 5169 |
| `SHIFT` left | low bits, sign not kept (`1073741829 SHIFT 1` = -2147483638) | - |
| `SHIFT` right | sign fills (`-3 SHIFT -1` = -2) | - |
| `i ** j`, j < 0 | 1 for i = 1; 1 or -1 for i = -1; else 0 | ND5 6694 |
| `0 ** 0` | 1 | **emulator only** |
| `**` that overflows | the low 32 bits (`3 ** 40` = 689956897) | ND5 6696 |

| logical shift (`SHL`) by a count of the size in bits or more | the value is not changed (HST05) | **emulator only** (ND5 5124: a trap condition) |

Two things in these probes are the front end's, not the host's. Both are fixed there
(BUGS.md H3 and H4, closed); what the real compiler does is in
`docs/measurements/backend-2026-10-11.md` 1.23 and 1.24:

- `v1 / v2` with both `INTEGER RANGE (0:65535)`: the real compiler widens and divides words with
  sign (`W2 / W3`), so `40000 / 0` is 2147483647. The first reading - "`UDIV` only for
  one-byte ranges" - was too short: `v1 / 7` and two `(0:1000)` operands are `UDIV` too. What
  decides is the TYPE of the divisor (a two-byte range above 32767).
- `h1 SHIFT n` with `h1` INTEGER2 and `n` INTEGER: the real compiler widens `h1` and shifts a
  word (`3 SHIFT 14` = 49152). The size is that of the wider operand, the count included; a
  value that is never negative is shifted logically in its own size (`planc_shl`).

## 2. OUTPUT formats (HSF01, HSF02)

Every line of section 5 about `#UTI4`, `#UTBY` and `#UTBO` was printed by the real library:

`I8` of 123456789 is ` *******`; `I1` of -15 is `15`; `I2` of -15 is ` *`; `I` and `I0` have no
field; `O4` of 0 is `   0`; `Z4` of 0 is `0000`; `O1` of 8 is `10`; `Z1` of 8 is `0`; `z4` of 8 is
`8`; `O3` of 4095 is ` **`; `Z3` of 4095 is `777`; `O11` of -1 is `37777777777`; `H8` of 255 is
`255`; -2147483648 prints as that in `I8`, `I14` and `O12`; `L5` of TRUE is five blanks and `T`;
`B8` of TRUE is `T`. `A5` of `abc` is `  abc`, `AL5` is `abc  `; `A3` of `abcdef` is `abc`, `AL3` is
`abc **`; `AL2` of `abc` is `ab *`, `AL1` is `a`; `A6` of `a$b` is three blanks, `a`, line end, `b`;
`A2` and `A3` of `p$$q` are `p$`; `A0` prints nothing.

## 3. `IF K RET`

Manual: "a subroutine return is performed with the flag bit remaining set" (ND5 8158). The
instruction trace of probe BE04 under nd500x shows it: `RETK` in `fail`, `IF K RET` in `mid`
returns with K set, `IF K RET` in the main program does not return (PREVB is 0: a stack
underflow, ND5 8188, a trap condition that is not enabled) and the program goes on with K
set. Checked again on the real program's trace on 2026-10-12 and found as said here;
`docs/measurements/backend-2026-10-11.md` 1.7, which had explained the same output another
way, is corrected.

## 4. REMOVE: what `#REMV` does

The trace of probe BE19 ends inside `#REMV` in `CALL 37'0B,0B`: **a record that is not in the
list ends the program with monitor call 0. There is no error exit.** Checked again on
2026-10-12 with two probes of its own (BE41: a handler around the `REMOVE` is not run; BE42:
the same for an empty list, which differs from RM 6073); `src/ir/ir.h` and
`docs/measurements/backend-2026-10-11.md` 1.13 are corrected and hold the routine's code.

A `NIL` record is not tested for: it is found at the end of the list, and the routine reads
and clears the word at address 0 + link offset. Under nd500x that word read 0 (nd500x mapped
segment 0 onto segment 1). Under SINTRAN III on nd100x with its ND-5000 the read is a PROTECT
VIOLATION and the program stops (2026-10-14, BE19, BE41, BE42; real-compiler-faults.md 3.8a).
The host stops there too since 2026-10-15 (runtime/planc_rt.h, PLANC_FIRST_DATA).

## 5. The real library, read from its code

Read from the code of `PLANC-LIB-F00` as linked into the domains of GEN24, BE18, BE19 and
GEN19 (`nd500-dis`, with hand decoding where it lost its place). Addresses are offsets in the
program segment of the domain named.

- **`#GETNO`** (GEN24 0B27): digits are added as `(acc + digit) * 10`, the result divided by 10
  at the end. The byte is read before the index is tested and the limit is length + 1, so a
  digit one byte past the format text is taken.
- **`#ERROR`** (0AEC): one blank, then width - 1 asterisks. Width 1: nothing. Width 0: counts
  down from -1.
- **`#SPASI`** (0A85): needs digits + sign; too wide gives minus the length of the star field.
- **`#UTI4`** (03AD): letters I, O, B in either case (mask 337B), Z only as a capital. B sends
  1 to 4 raw bytes. -2147483648 is a text of its own. O and Z print 32 bits without sign. A
  value that does not fit: star field, normal return, negative count. Unknown letter: decimal,
  no field.
- **`#UTBY`** (01DC): free format when the format is empty, does not start with A, is one
  character, or is `AL` alone. `$$` is one `$` and two positions; `$` is 15B 12B and one
  position. A cuts a long text; AL cuts it and adds a star field. Bytes are sent as they are.
- **`#UTBO`** (0331): with L, `width` blanks; then `T` or `F`.
- **`#OUTBYT`, `MON2`** (0B70, 0BBE): one monitor call 2B per byte; an error comes back with K
  set through every `IF K RET`.
- **`#DEMAND`** (BE18 0918, `ENTD`): `CLRK`; W1 = size + B.10B; if W1 >= TOS: `SETK`; else the
  old B.10B is the storage. Nothing rounded, nothing cleared.
- **`#NEW`** (BE19 07B2): heap header inside the array - next unused address, limit, 16 free
  lists by `size AND 17B`, first block at +110B; a block is two words (heap address or free link,
  size) and the storage, which is cleared. Blocks are used again only for the same size. No room:
  `RETK` with W1 = 0.
- **`#DISPOSE`** (08C0): block to the front of its free list; a pointer outside the heap is left
  alone; always `RET`.
- **`#APPD`** (090E, `ENTD`): nothing for NIL; a record already in the list is monitor call 0.
- **`#REMV`** (0938, `ENTD`): section 4.
- **`#FATA`** (GEN19 0070): `ASSERT VIOLATION AT ` and the return address as 11 octal digits,
  then monitor call 0. Two bytes it sends first were not worked out.

Not read: `#UTRE`, the input routines as far as they are not needed (`INPUT` is refused by the
front end). `#MON_P` (Monitor Call Package, `MON-CALL-LIB-A00`) was read on 2026-10-12 from
the domain of probe BE29: `docs/host/ndmonlib-review.md` section 5.

### Where the real library differs from the manual (PLANC Reference Manual chapter 9)

1. A field that is too small is one blank and width - 1 asterisks, not width asterisks.
2. No `ROUTINEERROR` for it: normal return, the out-value is negative.
3. Width 1 that is too small: the digits are printed anyway, without sign.
4. O and Z never print a minus sign; they print the 32-bit pattern.
5. Z that is too small prints the low digits.
6. -2147483648 ignores the width.
7. `Lw` is w + 1 characters.
8. A text longer than the width: A cuts it; AL cuts it and adds a star field.
9. `$` as a line end fills one position and is two characters.
10. `B` in `#UTI4` (raw bytes) and decimal for unknown letters (`H8` prints decimal) are not in
    the manual.
11. The width can take a digit that lies one byte after the format text.
12. `REMOVE` and `APPEND` end the program (record not in the list; record already in it), where
    the manual promises no error indication only for NIL and the empty list.

## 6. The terminal

- The emulator's shell prints a line end before `-- program exited`, so every `.out` ends with a
  line feed the program did not print. The gate adds one to our output.
- The oracle's log of BE14 holds no byte 0 where the program sends two (BYTES `t(1:4)` holding
  `ab` printed with `A4`). The host terminal does not write the byte 0. Which part of the
  emulator leaves it out was not found; **emulator only**.

## 7. Not measured

- The flag K after a text store whose source and target have the same length (the manual gives
  K = 0 for "source empty" and K = 1 for "dest full" and not which comes first). The host takes
  K = 0.
- Monitor call 32B, OutMessage: whether real SINTRAN sends zero bytes inside the text to the
  terminal (BUGS.md H1; what `#MON_P` hands over is measured).
- What SINTRAN III does at `IF K RET` in the main program. (For a `NIL` record in `REMOVE` it is
  measured: PROTECT VIOLATION, section 4.)
