# 32-bit values on the ND-100: what PLANC-100 F writes

Measured 2026-10-12 and 2026-10-13 on probes of `tests/oracle100` (their real objects and
program files are in `tests/nd100-golden`): LA to LE (round four), LF to LU, the QA to QG
and the QP probes (round five). Built in `src/planc/be-nd100/emit100_long.inc`; all of them are
on the lists of the gate `e2e_nd100` and are the real compiler's object, and LA to LU
the real program file too. Every listing line here is copied by
`tools/oracle/gendoc100.py` from a `NAME.CODE` file, the real BRF-LINKER's
`LIST-BRF-CODE` of the object the real PLANC-100 F wrote (the template is
`tools/oracle/doc-templates/long-patterns.tpl`). Addresses and words are octal; listing
addresses are one higher than load addresses. Nothing here was taken from the ND-500
back end.

An INTEGER4 is two words, the high word first. It is worked on in the register pair A,D
(A the high word, D the low word); the second operand of an operator goes into the pair
L,T (L high, T low). Sections 1 to 6 show the code by construct; section 8 is the rule
that says which operand goes where, 9 what the compiler remembers, 10 to 12 the
constants, the values that are never negative and the lists of address words, 13 what
the library's division does with a divisor of 0.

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

`a4 / 0` prints 3: section 13.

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

## 7. What is not measured, and what is refused

Refused by the back end, each with its own message (`BUGS.md` nd100 D20): a component
behind an address that is worked out; an element of a 32-bit array with two dimensions,
of an array declared in a routine, or with a constant index beyond 63; shifts, ABS, `**`,
AND / OR / XOR / NOT, `++` and `--` on 32-bit values; a 32-bit FOR variable; a 32-bit
WRITE parameter that is an element or a record component (probe LS: PLANC-100 F writes a
store of A,D into the stack element there that nothing reads); division and MOD of two
32-bit values the front end marks "without sign". Not measured: OUTPUT of an INTEGER4
with a format other than `I`.

## 8. Which operand goes where

Each operand of an operator is first only DESCRIBED, in the order written:

| operand | what is written for it at once |
|---|---|
| a constant, a data-element, a record component, an element with a constant index | nothing |
| an element whose index has to be worked out | the index, doubled, into A: `LDA I i ; SHA 1` |
| anything else | it is worked out; its value stands in A,D |

Then the operator says where each goes. Whatever stands in A (an index) or in A,D (a
value) at the moment something else needs A is put into the stack element first - `STA
,B t` for the index, `STD ,B t` for the value - and taken from there later. The words
for values that wait are taken by size: a single word never goes into a free pair
(`temp_get` / `slot_get` in `emit100.c`).

| operator | first, into L,T | then, into A,D |
|---|---|---|
| `a + b` | a | b |
| `a + constant` | - | a, and the constant added from the list (section 10) |
| `a - b` | the negative of b | a |
| `a rel b` | b | a |
| `a * b`, `a / b`, `a MOD b` | b is the parameter `STD ,X 6` | a |

For `+` the two sides change places first when the left one is a plain data-element or
a constant and the right one is neither. An operand that already stands in A,D goes into
L,T from there (`COPY SD DT ; COPY SA DL`) and the other one is loaded.

`(a4 + 1) + (b4 + 2)`, `(a4 + b4) - 5`, `(a4 + b4) + 5` (LQ): the left side waits only
when the right side needs A,D.

```
@@ LQ 622 636
@@ LQ 653 664
@@ LQ 701 712
```

`r1.c4 + la(i)` and `a4 + la(i)` (LQ): the index waits while the record component is
loaded; with a plain data-element on the left the two sides change places.

```
@@ LQ 1077 1112
@@ LQ 1126 1137
```

`la(i) + la(i + 1)` (LQ): two indexes wait.

```
@@ LQ 2036 2055
```

`5 + (a4 + b4)`, `5 - (a4 + b4)`, `r1.c4 + (a4 + 1)`, `(a4 + 1) + la(i)` (LR):

```
@@ LR 565 576
@@ LR 640 653
@@ LR 667 700
@@ LR 777 1015
```

Stores: the value is described first, then the place. `h4 =: la(i)` has the index first
because nothing is written for the value; `la(i + 1) + 1 =: la(i)` has the value first,
and it waits (LK); the value of a store into a plain data-element is that data-element,
loaded again when it is needed: `a4 =: b4 =: la(i)` (LR).

```
@@ LK 1221 1245
@@ LR 1560 1567
```

Calls. An operator that is a library call inside an argument that is not the first one
moves FREES like any call there: `add4(a4, a4 * b4)` (LR).

```
@@ LR 1270 1315
```

## 9. What is remembered of the pair A,D

The pair is known to hold a 32-bit data-element after its `LDD` or `STD` - one
data-element, the last one - and a load of it is left out. Probe LN, statement by
statement:

| source | code | says |
|---|---|---|
| `100000 =: a4 ; a4 =: b4 ; a4 + 1 =: c4` | `LDD * ; STD I a4 ; STD I b4 ; LDD I a4 ; RINC DD` | after the second store the pair is b4, not a4 |
| `a4 + b4 =: c4 ; c4 + 1 =: d4` | `... STD I c4 ; RINC DD` | a store leaves the data-element known |
| `a4 =: c4 ; b4 + c4 =: e4` | `STD I c4 ; COPY SD DT ; COPY SA DL ; LDD I b4` | the operand in A,D goes into L,T from there |
| `a4 =: c4 ; b4 * c4 =: e4` | `STD I c4 ; LDX ,B -176 ; STD ,X 6 ; LDD I b4` | kept over `LDX ,B` |
| `a4 * a4` (LH) | `LDD I a4 ; LDX ,B -176 ; STD ,X 6 ; LDD I a4` | not kept over a store through X |
| `IF a4 > b4 THEN 6 =: c4 ELSE 7 =: c4 ENDIF ; c4 + 1 =: d4` | `... STD I c4 ; LDD I c4 ; RINC DD` | forgotten at a label, also when both ways leave it (A is joined there, the pair is not) |
| `a4 =: c4 ; c4 CONVERT INTEGER =: v ; c4 + 1 =: d4` | `STD I c4 ; COPY SD DA ; STA I v ; LDD I c4` | forgotten when A is changed |
| `0 =: a4 ; 0 =: b4` | `LDD * ; STD I ; LDD * ; STD I` | a constant is not remembered |

```
@@ LN 510 520
@@ LN 624 633
@@ LN 1022 1043
@@ LN 1156 1165
```

Behind the skips and jumps of a relation the pair is what it was in front of them: `DO
WHILE b4 < c4 ; b4 + 1 =: b4` goes on with `RINC DD`, and `b4 - 1 =: b4 ; WHILE b4 > 3`
compares without a load (LG).

```
@@ LG 1550 1560
@@ LG 1574 1611
```

X is kept over all the instructions on the pairs: `add4(a4 + 1, b4 - 1)` has one `LDX
,B -176` (LK).

```
@@ LK 710 724
```

## 10. Constants

| where | code | probe |
|---|---|---|
| a value of its own, an argument, the left of `-`, `*`, `/` | `LDD *` a pair from the list, also for 0, 5 and -1 | LA, LF, LK |
| the right of `+` | `LDT *` the LOW word of the pair `; RADD ST DD ; RADD ADC DA`, and `ADD *` the HIGH word of the same pair when that is not 0; `+ 1` is `RINC DD ; RADD ADC DA` | LF, LQ |
| the right of `-`, from -127 to 127 | `SAT -c ; COPY DL` or `COPY CM1 DL` by the sign of -c | LF, LQ |
| the right of `-`, anything else | `LDD * ; COPY CM2 SD DT ; COPY ADC CM1 SA DL` | LF |
| the right of a relation or the left of `+` (in front of a plain data-element), from -127 to 127 | `SAT c ; COPY DL` / `COPY CM1 DL` | LB, LF, LR |
| the same, anything else (128 and -128 too) | `LDD * ; COPY SD DT ; COPY SA DL` | LF, LR |
| 0 on the right of a relation | nothing: the skips have no second register | LB, LG |

`a4 + 5` and `a4 + 65536` with their pairs (LF): the two instructions of the second one
reach the two words of ONE pair.

```
@@ LF 514 517
@@ LF 654 661
@@ LF 706 707
@@ LF 733 734
```

`a4 - 5`, `a4 - 128`, `5 + a4`, `70000 + a4`, `5 - a4` (LF):

```
@@ LF 736 742
@@ LF 756 764
@@ LF 1066 1073
@@ LF 1107 1115
@@ LF 1131 1137
```

## 11. Values that are never negative

A 32-bit RANGE from 0 up (`INTEGER RANGE (0:100000)`) is compared without sign in the
HIGH words too: `MGRE` in the first skip. One such operand is enough; a 16-bit value
that is never negative and was widened does not do it (LJ: `u > a4` is `SKP DL GRE SA`).
With 0 on the right `>` and `>=` have `SKP MGRE SA`, `<` and `<=` keep the jump on the
sign of A. `r4 > q4`, `r4 < 5` (LT); `r4 > 0`, `r4 < 0` (LU):

```
@@ LT 1044 1053
@@ LT 1167 1176
@@ LU 1306 1313
@@ LU 1345 1352
```

The 16-bit division and MOD found on the way (`emit100.c`, `binary`): the DIVIDEND alone
decides how it is made 32 bits for `RDIV` - one that is never negative with zeros (`SWAP
CLD SA DD`), any other with its sign (`SAD SHR 20`) - whatever the divisor is; MOD is the
same and `COPY SD DA`. A divisor of a type that reaches above 32767 makes it a 32-bit
division, a call of `5IDV` / `5IMOD`. `w / u`, `u MOD w`, `u MOD 7`, `w / b` (LU):

```
@@ LU 533 547
@@ LU 563 570
@@ LU 665 672
@@ LU 1030 1034
```

## 12. The lists of address words

Three things about where PLANC-100 F writes its lists came out of the 32-bit probes;
they are built in `emit100_regs.inc` (P4, P5).

**A constant pair takes two words of the list.** The list is not simply written 124
words past its oldest word: each thing on it has the place it will get, and the list is
measured from the smallest of "where it was put on the list, less the words in front of
it, less its own words beyond the first". With single words that is the oldest one.
With a pair as the oldest the list comes 123 words past it (QP1), with a single word
and a pair one word later 123 past the single word (QP3), with single constants in the
same places 124 (QP2, QP4):

```
@@ QP1 711 712
@@ QP1 1103 1105
@@ QP3 711 713
@@ QP3 1103 1105
@@ QP2 711 712
@@ QP2 1104 1106
```

**In front of the first skip of a relation between 32-bit values the limit is 119**,
five less than 124, whatever the relation (three to five words). The first skip at 118:
no list; at 119: the list stands in front of it (QA118, QA119; the same for `=`, `><`,
`>=` and the forms with 0: QB, QC, QG, QD, QE, QF):

```
@@ QA118 662 672
@@ QA119 663 673
```

With 0 on the right the first word is a jump on A from the start (JAN, JAF) and counts
as ONE word; the jump inside a relation, to the instruction behind its last jump, keeps
no word of a list.

**A jump whose label stands at the very place a list is written gets no word in that
list.** In LD the jump over the ELSE part at 667 goes to 715, straight behind the list
that starts at 672; the calls at 567 and 570 reach the words of the LAST list (766,
767), exactly 127 words on - which they can only if no word was counted for that jump:

```
@@ LD 567 570
@@ LD 667 673
@@ LD 764 767
```

## 13. `a4 / 0` is 3: what the library does

`100000 / 0` prints 3, `-100000 / 0` prints -3, `100000 MOD 0` prints 100000 (probe LH;
the divisor a data-element holding 0, and the constant 0). That is the real library
routine `5IDV`, not the emulator: its code, read from a real program file (LH.PROG,
3207B to 3373B; `5IMOD` at 3104B is PLANC code itself, `a - (a / b) * b`), is

1. **A divisor that fits 16 bits and is not 0**: the machine's own division, `RDIV ST`
   (3230-3237); if the quotient does not fit 16 bits the division is done again in
   three steps (3240-3302).
2. **Any other divisor, 0 among them** (3303-3371): the sign of the result is the sign
   of dividend-high XOR divisor-high; both are made positive; the dividend is shifted
   right, counting, until its high word is no longer above the divisor's high word
   (3331-3336); then, one round more than the number of shifts, the divisor is
   subtracted, a 1 goes into the quotient when the result is not negative, and the
   remainder is shifted left (3342-3361).

There is NO test for a divisor of 0. Subtracting 0 never goes negative, so every round
puts a 1 into the quotient: the result is 2^(n+1) - 1 where n is the number of shifts
that bring the dividend's high word down to 0 - 1 for a dividend below 65536, 3 for
100000 (high word 1), 7 for 200000 (high word 3) - with the sign of the dividend. No
error exit is taken and no handler runs. The manual does not promise more: OVERFLOW is
raised by "hardware checks only" (RM 7564-7565), and this path does no hardware
division. So ours calls the same routine with the same registers and gets the same 3;
nothing is worked out in another way. Run: 3 and -3 (LH); the values for other
dividends are read from the code, not measured.
