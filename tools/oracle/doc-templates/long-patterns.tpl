# 32-bit values on the ND-100: what PLANC-100 F writes - measured, NOT built

Measured 2026-10-12 on the probes LA, LB, LC, LD and LE of `tests/oracle100` (their real
objects are in `tests/nd100-golden`; none is on a list of the gate, because the ND-100
back end refuses 32-bit values: `BUGS.md` nd100 D20). Every listing line is copied by a
script from a `NAME.CODE` file, the real BRF-LINKER's `LIST-BRF-CODE` of the object the
real PLANC-100 F wrote. Addresses and words are octal; listing addresses are one higher
than load addresses. This file is for whoever builds `src/be-nd100/emit100_long.inc`:
nothing here was taken from the ND-500 back end, and nothing here is built.

An INTEGER4 is two words, the high word first. It is worked on in the register pair A,D
(A the high word, D the low word); the second operand of an operator goes into the pair
L,T (L high, T low).

## 1. Load, store, constants

`100000 =: a4 ; 5 =: b4 ; a4 =: c4` (LA): a constant is a PAIR of words in the list,
loaded with `LDD *` - also a small one, also 0 and -1 (there is no STZ and no SAA for a
32-bit place); a data-element is `LDD I` / `STD I`.

```
@@ LA 507 514
```

The pairs for 100000, 5, 0 and -1:

```
@@ LA 677 700
@@ LA 702 703
@@ LA 722 723
@@ LA 1126 1127
```

## 2. Add, subtract, minus

`a4 + b4 =: c4`: the RIGHT operand is loaded and moved to L,T, the left is loaded, the
low words are added and the high words with the carry (LA):

```
@@ LA 530 536
```

`a4 - b4 =: c4`: the right operand is NEGATED on its way into L,T (`COPY CM2 SD DT ; COPY
ADC CM1 SA DL`), then the same addition:

```
@@ LA 552 560
```

A constant on the right. `a4 + 1` is `RINC DD ; RADD ADC DA`; `a4 - 1` puts -1 into T and
L (`SAT -1 ; COPY CM1 DL`); `a4 + 70000` takes the low word of the pair into T with `LDT
*`, adds the carry, and adds the high word with `ADD *`:

```
@@ LA 574 577
@@ LA 613 620
@@ LA 634 641
```

`- a4`:

```
@@ LA 655 660
```

When the left side is worked out it WAITS in two words of the stack element (`STD ,B
-172`) while the right operand goes into L,T: `a4 + b4 - i4 =: d4`. When the right side
is worked out and the left is a data-element, the right side is negated from A,D into
L,T directly: `b4 - (a4 + i4) =: d4`:

```
@@ LA 772 1007
@@ LA 1023 1036
```

## 3. Relations

The right operand into L,T, the left into A,D, then two or three skips: the high words
with sign, the low words WITHOUT sign (MLST, MGRE). `a4 = b4`, `a4 >< b4`, `a4 < b4`, `a4
> b4`, `a4 <= b4` in that order, each followed by `1 =: v ELSE 2 =: v` and an OUTPUT (LB;
the probe has `>=`, comparisons with 0 and with constants behind these):

```
@@ LB 502 665
```

## 4. Multiply, divide, MOD: the library

`a4 * b4`, `a4 / b4`, `a4 MOD b4` are calls of `5IMU`, `5IDV`, `5IMOD` with the RIGHT
operand as a two-word parameter (words 6 and 7 of the new stack element) and the LEFT
operand in A,D like an in-value; the result comes back in A,D, and the word after the
call is the error exit. A constant operand is a pair from the list (`a4 * 3`, and `a4 *
2` too: there is no shift). The whole main program of LC:

```
@@ LC 503 671
@@ LC ~ REF 5I
```

`a4 / 0` printed 3 under nd100x; what the library does there was not looked at.

## 5. Between 16 and 32 bits

A 16-bit value with sign becomes 32 bits with `SAD SHR 20` (A into D, the sign into A),
one that is never negative with `SWAP CLD SA DD` (A into D, zeros into A); a 32-bit
value becomes 16 bits with `COPY SD DA` (the low word). `w =: a4`, `a4 + w`, `w + a4`,
`u =: a4` (u an `INTEGER RANGE (0:65535)`), `a4 + u`, `a4 CONVERT INTEGER =: v`, `IF a4 >
w`, `OUTPUT(1,'I8',u)`, `w * w =: a4` (the multiplication is done in 16 bits, then
widened: the program prints 24464 for -300 * -300) - the whole main program of LD:

```
@@ LD 504 672
```

`OUTPUT(1,'I8',u)` of a 16-bit number without sign (740-744) is built: `emit100.c`,
`IRS_OUTPUT_INT`; probe OU1.

## 6. Parameters, values, locals, array elements

An INTEGER4 parameter is two words of the stack element; the argument is stored with
`STD ,X k`. An INTEGER4 in-value and out-value are in A,D. A WRITE parameter is copied
back with `LDD ,X k ; STD`. An element of an `INTEGER4 ARRAY` is two words: the index
is doubled. The routines and the main program of LE:

```
@@ LE 471 725
```

## 7. What is not measured

The register memory for the pair A,D (LD 633-636 shows one case: `70000 =: a4 ; a4
CONVERT INTEGER =: v` is `LDD * ; STD I a4 ; COPY SD DA ; STA I v` - no load of a4);
INTEGER4 as a FOR variable; INTEGER4 in records; shifts; a wide RANGE that is not
INTEGER4; OUTPUT of an INTEGER4 with a format other than `I`.
