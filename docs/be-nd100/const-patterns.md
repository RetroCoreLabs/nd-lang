# Arithmetic between constants on the ND-100: what PLANC-100 F works out, and how

Measured 2026-10-13 on the real PLANC-100 F (`ND-100 PLANC COMPILER - APRIL 18, 1985
VERSION F`) with the probes `tests/oracle100/KG1` to `KGJ`, which
`tools/oracle/genkg100.py` writes. Every value below was printed by the program the real
compiler and the real BRF-LINKER built; the listing lines are copied out of the linker's
`LIST-BRF-CODE` by `tools/oracle/gendoc100.py` from
`tools/oracle/doc-templates/const-patterns.tpl`. It closes `BUGS.md` nd100 D22; the
front end's part is `src/planc/fe/fold100.inc` and `fold_constants` in `src/planc/fe/lower.c`.

## 1. A part between constants is one constant in the object

No object of the probes refers to `5IMU`, `5IDV` or `5IMOD`, and no multiply, divide or
shift instruction stands in the code: the value is there as a constant. `7 / 0 =: l4`
with an `INTEGER4` is the load of a constant pair and the store, the pair being 0 and 1
(KG2):

```
503     24052 LDD * 52
504     21053 STD I * 53
555        24 LNF 2
555         0 STZ *
556         1 STZ * 1
```

Only a part whose operands are ALL constants is worked out, as in PLANC-500 G. With `a`
an INTEGER that A holds (KG9): `a + 4 * 2` is one add of 8; `2 + 4 + a` is the constant
6 and the add of a; `a + 4 + 2` stays two adds (it is `(a + 4) + 2`):

```
1011   170401 SAA 1
1012     5165 STA I * 165
1013   172410 AAA 10
1014     5164 STA I * 164
1031   170406 SAA 6
1032    61145 ADD I * 145
1033     5145 STA I * 145
1050    45127 LDA I * 127
1051   172404 AAA 4
1052   172402 AAA 2
1053     5125 STA I * 125
```

A `CONSTANT` name is a constant here: `k7 * 2 + a` is `SAA 16 ; ADD I a` and `k7 + k3`
is 10 (KG8, KG9).

## 2. The width is 32 bits; the result is cut where it is used

| source | stored into | prints | probe |
|---|---|---|---|
| `300 * 300` | INTEGER4 | 90000 | KG1 |
| `300 * 300` | INTEGER | 24464 (90000 cut to 16 bits) | KG1 |
| `40000 + 40000` | INTEGER | 14464 | KG1 |
| `2147483647 + 1` | INTEGER4 | -2147483648 | KG1 |
| `-2147483647 - 2` | INTEGER4 | 2147483647 | KG1 |
| `100000 * 100000` | INTEGER4 | 1410065408 | KG1 |
| `100000 * 100000 / 100000` | INTEGER4 | 14100 (no more than 32 bits are kept) | KG1 |
| `65536 * 65536` | INTEGER4 | 0 | KGI |
| `70000 AND 65537` | INTEGER4 | 65536 | KG8 |
| `l4 + 300 * 300` (l4 = 0) | INTEGER4 | 90000 | KG9 |
| `2 ** 14`, `2 ** 15` | INTEGER | 16384, -32768 | KG4 |

A relation between constants is worked out in 32 bits too: `40000 > 30000` holds and
`65536 = 0` does not (KGI) - in 16 bits both would be the other way.

## 3. The operators that give what PLANC-500 G gives

`+ - *` wrap in 32 bits (the table above). `AND OR XOR NOT` bit by bit: `6 AND 3`, `6 OR
3`, `6 XOR 3`, `NOT 6`, `NOT 0`, `NOT (-1)` are 2, 7, 5, -7, -1, 0 (KG8, KGI). The
minus and ABS wrap: `- 7`, `ABS (3 - 7)`, `ABS (-2147483647 - 1)`, `-(-2147483647 - 1)`
are -7, 4, -2147483648, -2147483648 (KG8, KGI). The relations are with sign.

## 4. Division: the compiler's own copy of the library routine

The program file of the compiler, `PLANC-100-F00:PROG`, holds the library routines
`5IMU` and `5IDV` word for word (words 164551B to 165002B of the file, counted from 0,
against 3140B to 3371B of a linked program; only the two address words at 3205B and
3206B differ), and every value measured is what
`5IDV` gives (`docs/be-nd100/long-patterns.md` 13 has the routine).

The quotient, cut towards zero - 41 divisions measured, among them:

| source | prints | source | prints |
|---|---|---|---|
| `7 / 3`, `(-7) / 3`, `7 / (-3)` | 2, -2, -2 | `1000000 / 7`, `(-1000000) / 7` | 142857, -142857 |
| `1000000 / 70000` | 14 | `2147483647 / 1` | 2147483647 |
| `2147483647 / 32767`, `/ 32768` | 65538, 65535 | `2147483647 / 65535`, `/ 65536` | 32768, 32767 |
| `(-2147483647 - 1) / (-1)` | -2147483648 | `(-2147483647 - 1) / 3` | -715827882 |
| `(-2147483647 - 1) / 32767`, `/ (-32767)` | -65538, 65538 | `(-1073741824) / (-32768)` | 32768 |
| `(-2147483647) / 65536`, `/ 32768` | -32767, -65535 | `1073741824 / (-32768)` | -32768 |

**A divisor of 0** (KG2, KGA): the routine has no test for it and takes the path for a
divisor that does not fit 16 bits. The result is 2^(n+1) - 1, n being the number of
times the dividend has to be halved until its high word is 0, with the sign of the
dividend:

| source | prints |
|---|---|
| `7 / 0`, `100 / 0`, `1 / 0`, `0 / 0` | 1 |
| `(-7) / 0`, `(-100) / 0`, `(-1) / 0` | -1 |
| `2147483647 / 0` | 65535 |
| `(-2147483647 - 1) / 0` | 0 |

At run time the same routine gives `100000 / 0` = 3 (probe LH). The compiler gives no
message. PLANC-500 G gives 2147483647, -2147483648 and 0 there.

**Where the routine is wrong** (KGJ, a written difference: `BUGS.md` nd100 D25). With
the dividend -2147483648 and a divisor of 32768 or more in size the routine does not
give the quotient:

| source | PLANC-100 F | the quotient (ours) |
|---|---|---|
| `(-2147483647 - 1) / 65536` | -1 | -32768 |
| `(-2147483647 - 1) / 32768` | -1 | -65536 |
| `(-2147483647 - 1) / (-32768)` | -65536 | 65536 |
| `(-2147483647 - 1) / 65535` | -1 | -32768 |
| `(-2147483647 - 1) / (-65536)` | 1 | 32768 |
| `(-2147483647 - 1) MOD 65536` | -2147418112 | 0 |

**A divisor of -2147483648** (KGF): the real compiler never finishes - the loop at 3331B
of the routine ends when the divisor's high word is no longer below the dividend's, read
with sign, and 100000B is below every word. Ours gives the quotient, 0 (1 for
-2147483648 itself).

## 5. MOD is a - (a / b) * b

That is the library's `5IMOD`, and it fits every value: `7 MOD 3`, `(-7) MOD 3`, `7 MOD
(-3)`, `(-7) MOD (-3)` are 1, -1, 1, -1 (KG1); `7 MOD 0` and `(-7) MOD 0` are 7 and -7,
`0 MOD 0` is 0, `100 MOD 0` is 100 - the quotient is multiplied by 0 (KG3, KGA);
`(-2147483647 - 1) MOD (-1)` is 0 (KGA); `1000000 MOD 70000` is 20000 (KGD); `(-7) MOD
32768` is -7 and `100000 MOD (-32768)` is 1696 (KGH). PLANC-500 G gives 0 for `MOD 0`.

## 6. `**`: the exponent is 16 bits

| source | prints | source | prints |
|---|---|---|---|
| `2 ** 10`, `2 ** 16`, `2 ** 31`, `2 ** 32` | 1024, 65536, -2147483648, 0 | `3 ** 40`, `(-2) ** 31` | 689956897, -2147483648 |
| `0 ** 0`, `2 ** 0`, `0 ** 5`, `(-3) ** 3` | 1, 1, 0, -27 | `2 ** 100`, `3 ** 100`, `(-3) ** 101` | 0, -818408495, -1839741811 |
| `7 ** 65536`, `7 ** 65537` | 1, 7 | `3 ** 32768`, `3 ** 65535`, `3 ** 65539` | 0, 0, 27 |
| `2 ** (-1)`, `0 ** (-1)`, `3 ** (-1)`, `(-2) ** (-1)`, `2 ** (-2)` | 0 each | `1 ** (-1)`, `1 ** (-2)`, `(-1) ** (-1)`, `(-1) ** (-2)`, `(-1) ** (-3)` | 1, 1, -1, 1, -1 |
| `3 ** (-65535)` | 3 | `1 ** 100000`, `(-1) ** 65537` | 1, -1 |

So the exponent is its low 16 bits read with sign (65537 is 1, 32768 is negative,
-65535 is 1), the product wraps in 32 bits, and a negative exponent gives 1 for the base
1, 1 or -1 for the base -1 and 0 for every other base (KG4, KG5, KGE, KGH). PLANC-500 G
takes all 32 bits of the exponent.

## 7. SHIFT: the count is 6 bits

The count is its low six bits read as -32 to 31: 0 to 31 shift left, bits falling out;
-1 to -31 shift right, the sign filling in; -32 leaves the value as it is (KG6, KG7,
KGB, KGC).

| source | prints | source | prints |
|---|---|---|---|
| `7 SHIFT 2`, `(-8) SHIFT (-1)`, `1 SHIFT (-1)` | 28, -4, 0 | `1 SHIFT 15`, `16`, `31` | 32768, 65536, -2147483648 |
| `(-8) SHIFT (-31)`, `(-8) SHIFT (-32)` | -1, -8 | `1 SHIFT 32`, `33`, `40`, `63` | 1, 0, 0, 0 |
| `1 SHIFT 64`, `65`, `96`, `127`, `128`, `129` | 1, 2, 1, 0, 1, 2 | `1 SHIFT 160`, `223`, `224`, `225`, `255`, `256`, `257` | 1, -2147483648, 1, 0, 0, 1, 2 |
| `64 SHIFT 250`, `1 SHIFT (-250)` | 1, 64 | `1073741824 SHIFT (-30)`, `(-31)`, `(-32)`, `(-33)` | 1, 0, 1073741824, 0 |
| `1073741824 SHIFT (-63)`, `(-64)`, `(-65)` | -2147483648, 1073741824, 536870912 | `(-8) SHIFT (-33)`, `(-40)`, `(-64)` | 0, -134217728, -8 |

Six bits with sign is the count of the ND-100's shift instructions. The value for a
count of -32 was measured under the emulator nd100x only. PLANC-500 G takes the low byte
of the count and shifts only from -31 to 31.

## 8. A condition between constants has no compare

`IF 3 > 4 THEN 1 =: b ELSE 2 =: b ENDIF` is a jump over the THEN part, the THEN part,
its jump, the ELSE part; a condition that holds has no jump in front (KGI: `NOT TRUE`,
then `3 = 3`):

```
766    124004 JMP * 4
767    170401 SAA 1
770      5325 STA I * - 53
771    124003 JMP * 3
772    170402 SAA 2
773      5322 STA I * - 56
1010   170401 SAA 1
1011     5304 STA I * - 74
1012   124003 JMP * 3
1013   170402 SAA 2
1014     5301 STA I * - 77
```

`IF k7 > k3 THEN 3 =: b ENDIF` is only the store; `DO WHILE 3 > 4` never runs its body;
`TRUE AND FALSE`, `TRUE OR FALSE`, `NOT TRUE` and `kt AND FALSE` with a `CONSTANT kt =
TRUE` are worked out; a relation as a value too (`3 > 4 =: f`). KG8, KGI.

## 9. What the back end does with the constant that comes out

`a + 0`, `a + (3 - 3)` and `a - 0` write no add; `0 + a` is written out; `a * 1` is a
(KG9, `binary` in `src/planc/be-nd100/emit100.c`):

```
1070    45107 LDA I * 107
1071     5107 STA I * 107
1124   170400 SAA 0
1125    61052 ADD I * 52
1126     5052 STA I * 52
```

An index, a bound and an argument between constants are the one constant: `7 =: ia(1 +
1)` is `SAA 7 ; SAX 2 ; STA ,X I`; `by(8 + 300)` has the index from a word with 308;
`INTEGER ARRAY : ia(0:2 * 3)` and `BYTES : by(0:9 + 300)` have the bounds 6 and 309;
`sub(65 + (299 MOD 26), by)` passes 78 (KG9).

Found beside it: a data-element of the module stored into itself, `b =: b` as a
statement, is no instruction at all (KG8, KGI; `statement` in `emit100.c`).

## 10. The highest index of an array argument: one word per array

The descriptor of an array argument takes its highest index from a word of a list when
it does not fit `SAA`. That word belongs to the ARRAY: `sub(b1) ; sub(b1)` with
`b1(0:309)` load ONE word; `b2(0:309)` has another, the INTEGER array `ia(0:309)` a
third; the constant 309 of a statement has a word of its own each time (PW1; behind a
list the word written there is used while it is in reach, PW2). `bound_word` in
`emit100.c`; it was the first difference of the chat source CHATARR (`BUGS.md` nd100
D24).

```
2205    44104 LDA * 104
2206   144151 SWAP CLD SA DD
2207    50103 LDT * 103
2210    54602 LDX ,B - 176
2211    32006 STF ,X 6
2212   135101 JPL I * 101
2213   135101 JPL I * 101
2214    44075 LDA * 75
2215   144151 SWAP CLD SA DD
2216    50074 LDT * 74
2217    54602 LDX ,B - 176
2220    32006 STF ,X 6
2221   135072 JPL I * 72
2222   135072 JPL I * 72
2311        1 LF 465 STZ ,B 65
2312        2 LR 456
2313        2 LR 2144
2314       20 REF 5ERET
2315        1 LF 465 STZ ,B 65
2316        2 LR 711
2317        1 LF 465 STZ ,B 65
```

## 11. Not measured

A character constant, an enumeration value or `SIZE(...)` as an operand of such a part
(left an operation, as for the ND-500: `fold_measured` in `lower.c`); `TRUE = FALSE`;
how PLANC-100 F multiplies for `**`; a count of -32 on a real machine.
