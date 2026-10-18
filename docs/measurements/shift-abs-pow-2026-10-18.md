# NOT, SHIFT, ABS and `**` on the ND-100: what the real compiler does

Measured 2026-10-18 on the real PLANC-100 F, the real BRF-LINKER C01 and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`, `tools/oracle/README-ND100.md`). Evidence is the object the real
compiler writes (the linker's `LIST-BRF-CODE`), the messages, and what the program prints. 184 probes in
`tests/oracle100`, names `XA` to `XZ` (each has `NAME.PLNC`, `NAME.diag`, `NAME.out`; the real object is
`tests/nd100-golden/NAME.BRF`). Built from this: `src/be-nd100/emit100_shift.inc`, plus a few lines of
`src/fe/lower.c` (the sizes of `SHIFT` and `**` for the ND-100) and four register-memory rules (section 6).
Ours is the real object word for word for 181 of the 184; the other three are in section 7.

Before this work the ND-100 back end refused all four operators for every size, also `NOT i` and
`ABS i` on 16 bits (`BUGS.md` D20 said 32 bits only).

## 1. NOT

Every bit is turned with the machine's `COPY CM1`. Nothing else is written: no mask, no folding.

| Source | Code | Probes |
|---|---|---|
| `NOT i =: j` | `COPY CM1 SA DA` (146355B) | XA1, XC2 to XC6 |
| `NOT a4 =: b4` | `LDD I a4 ; COPY CM1 SA DA ; COPY CM1 SD DD ; STD I b4` (A first, then D; 146355B, 146311B) | XB1, XH1 to XH8 |
| `NOT u` with `u` a range from 0 | the same as for an INTEGER (prints 25535 for 40000) | XS4 |
| `NOT i` into a 32-bit place | the value, `SAD SHR 20` | XH7 |

`NOT a4` as an ARGUMENT of a routine is a message of the real compiler, `INVALID PARAMETER LIST "R4"`,
also when the parameter is an INTEGER4 (XX6, XX61). `r4(a4 ** 2, NOT i)`, `r4(ABS a4, ...)` and
`r4(a4 SHIFT 2, ...)` are fine (XX63 to XX65). See `real-compiler-faults.md` 3.15.

## 2. ABS

A jump over the minus, `JAP`, not a skip and a jump (so the lists of address words count ONE word).

| Source | Code | Probes |
|---|---|---|
| `ABS i` | `LDA I i ; JAP * 2 ; COPY CM2 SA DA` (130002B, 146755B) | XA3, XF1 to XF3 |
| `ABS a4` | `LDD I a4 ; JAP * 3 ; COPY CM2 SD DD ; COPY ADC CM1 SA DA` (the words of the 32-bit minus: 146711B, 147355B) | XB3, XL2 to XL6 |
| `ABS u` (range from 0) | the same | XS5 |

The registers: A and the pair are unknown behind the label, X is what it was (`r2(1, ABS i)` has no
`LDX` before the `STA ,X 7`: XX73, XX4).

## 3. SHIFT

The shift instruction has a 6-bit count field. The real compiler uses ONLY those six bits of the
count, with no test, so a count of 32 is the field 40B (a right shift by 32), 64 is the field 0 and
300 is the field 54B.

**A constant count** c: the instruction with the field `c AND 63`. SHA is 154400B + field for a 16-bit
value, SAD 154600B + field for a 32-bit value, SHA ZIN 156400B + field for a 16-bit value that is never
negative (zeros come in from the left). A count of 0 is written (`SHA 0`).

| 16 bits (`i = 5`) | word | prints | | 32 bits (`a4 = -100000`) | word | prints |
|---|---|---|---|---|---|---|
| `SHIFT 0` | 154400B | 5 | | `SHIFT 0` | 154600B | -100000 |
| `SHIFT 15` | 154417B | -32768 | | `SHIFT 16` | 154620B | 2036334592 |
| `SHIFT 16` | 154420B | 0 | | `SHIFT 31` | 154637B | 0 |
| `SHIFT 32` | 154440B | 5 | | `SHIFT 32` | 154640B | -100000 |
| `SHIFT 33` | 154441B | 0 | | `SHIFT 63` | 154677B | -50000 |
| `SHIFT 64` | 154400B | 5 | | `SHIFT 64` | 154600B | -100000 |
| `SHIFT 300` | 154454B | 0 | | `SHIFT 300` | 154654B | -1 |
| `SHIFT (-1)` | 154477B | -3 (of -5) | | `SHIFT (-1)` | 154677B | -50000 |

(XD1 to XDF, XJ0 to XJJ; the others are in the probes.)

**Any other count** (a data-element, a local, a value that is worked out, an element, a call, a 32-bit
value - its low word, `COPY SD DA`): the count is made into the instruction in T and the instruction is
EXECUTED:

    <count into A> ; AND (the word 77B) ; ADD (the word 154400B / 154600B / 156400B) ; COPY SA DT ;
    <the left side into A or A,D> ; EXR ST (140660B)

Both words are words of the list of address words, a new word every time (a number). Probes XE1 to XE6,
XK1 to XKD, XS3.

Order: the COUNT first, then the left side. A left side that is a constant, a data-element or an element
of a word array whose index needs no A is loaded last (`ia(i) SHIFT j` is `LDA I j ; AND ; ADD ; COPY SA
DT ; LDX I i ; LDA ,X I ia ; EXR ST`: XXA1, XXA2). A left side that has to be worked out is put into a
word of the stack element before the count and taken back after it (`(i+1) SHIFT j` is `LDA I i ; AAA 1 ;
STA ,B t ; <count> ; LDA ,B t ; EXR ST`: XE2, XK2). For a 32-bit element the doubled index waits the same
way (`la(i) SHIFT j`: XUA).

**The strange word.** When the count is NOT a plain 16-bit data-element, local or constant - it was worked
out, is an element, a call, or is 32 bits wide - the instruction word is also stored into a word of the
stack element (`STA ,B t`) behind `COPY SA DT`, and nothing reads it (XE3, XE4, XK3, XK5, XUC, XT4). The word
is taken like every word for a waiting value and given back after the `EXR`. A plain count has no such store
(XE1, XK1).

**The size** of the result is the size of the LEFT side whatever the count is: `i SHIFT a4` is a 16-bit shift
that is widened after (`SAD SHR 20`), `5 SHIFT a4` too (a constant that fits 16 bits is a 16-bit value),
`a4 SHIFT i` is a 32-bit shift (XK1, XK6 to XK8). `src/fe/lower.c`, `shift`.

## 4. `**`

A library routine; the EXPONENT is the one parameter word 6 of the new stack element, the base is in A or
in A,D:

| Base | Routine | Result | Probes |
|---|---|---|---|
| 16 bits (also the constant 2 in `2 ** a4`) | `5IXI` | A | XA4, XG1 to XG7, XM7 to XMA |
| 32 bits | `5DIXDI` | A,D | XB4, XM1 to XM6, XMB to XMD |

The exponent is ONE word for both: a 32-bit exponent is stored as its low word (`COPY SD DA`), a constant
0 is `STZ ,X 6`, any other is worked out into A. The base is loaded last:

    i ** j            (j in A) LDX ,B -176 ; STA ,X 6 ; LDA I i ; JPL I (5IXI ; JPL I (5ERET
    (i+1) ** 2        LDA I i ; AAA 1 ; STA ,B t ; SAA 2 ; LDX ,B -176 ; STA ,X 6 ; LDA ,B t ; JPL ...
    a4 ** 3           SAA 3 ; LDX ,B -176 ; STA ,X 6 ; LDD I a4 ; JPL I (5DIXDI ; JPL I (5ERET
    i ** 0            LDX ,B -176 ; STZ ,X 6 ; LDA I i ; JPL ...
    ia(i) ** 2        SAA 2 ; LDX ,B -176 ; STA ,X 6 ; LDX I i ; LDA ,X I ia ; JPL ...

`i ** 2` with a 16-bit `i` is a 16-bit result (`h1 ** 2` of the ND-500 is widened first; here nothing is).
`a4 ** 2 ** 2` is `(a4 ** 2) ** 2` (XMF); the result of the inner one waits in two words. Like `5IMU` the
call is a call: inside an argument that is not the first FREES is moved (XX71, XX77 measured; the move is
built the way `5IMU` has it).

## 5. NOT built, refused by name

- `**` of an array element whose index is worked out: PLANC-100 F describes the index into X first, keeps
  it over the store of the exponent (`STX ,B t ... LDX ,B t`, XXA3). Ours refuses ("** of an array element
  whose index is worked out"); the probe is on no list.
- `SHIFT` of a BYTES element, a record component or an element whose index is worked out by a count that
  is worked out: not measured.
- a store inside an operand of one of the four operators; an exponent beyond 16 bits as a constant; an
  operand of one byte.

## 6. The register memory

Four rules the new code needed, each with its probe (a rule block in the code):
1. `STZ ,X n` keeps A and the pair A,D (`i ** 0`, `a4 ** 0`: XG5, XM5). A store of A through X still forgets A.
2. `COPY CM1 SA DA` and `COPY CM1 SD DD` (NOT) and `EXR ST` keep X: no second `LDX` before the next `STA ,X`
   (XX2, XX61, XX75, XX76).
3. X is what it was behind the label of an ABS (XX4, XX73).
4. `a AND b` and `a OR b` with `b` in A and `a` another data-element take `a` from memory (`AND I a`):
   the rule `a + b` has (XC5). Measured here for AND with two data-elements; `OR` and the other forms are in
   the E5 probes.

## 7. The three that differ

- XX6, XX61: the real compiler says `INVALID PARAMETER LIST "R4"` for `r4(NOT a4, ...)` and writes code for
  the rest; ours has no such message and writes the call. On no list (`BUGS.md` D20).
- XXA3: refused (section 5).
