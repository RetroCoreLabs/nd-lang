# Two operands, one of them an array element: both are described first

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/EL5`
(relations), `EL6` and `EL8` (`+ - * / MOD`), `EL7` (the same with parameters and
locals), `EL9` (an operand that needs X or A while the index of the other one stands
there) and `ELA` (where the real compiler's result is not the manual's). The probes are
written by `tools/oracle/probes100/genp8.py`; an `OUTPUT` stands behind every measured
line, so each starts with nothing known in A, T and X. The listing lines are copied out
of the linker's `LIST-BRF-CODE` by `tools/oracle/gendoc100.py` from
`tools/oracle/doc-templates/pair-patterns.tpl`. Built in
`src/planc/be-nd100/emit100_pair.inc`, which cites this file as "PP n".

In the probes `sa`, `sb` are `BYTES (0:29)`, `ia`, `ib` are `INTEGER ARRAY (0:19)` and
`i`, `j`, `k`, `x`, `r` are INTEGERs of the module.

## 1. The rule

It is the rule of a store into an element (`store-patterns.md`) and of 32-bit values
(`long-patterns.md` section 8), for the two operands of an operator or a relation.

**Step 1.** Each operand is DESCRIBED, the left one first:

| the operand | what is written when it is described |
|---|---|
| a constant, a data-element, a parameter, a local | nothing |
| an element whose index is a constant or a data-element | nothing |
| an element whose index is `data-element + or - a constant` | the index into X: `LDX ; AAX` |
| an element with any other index | the index into A |
| any other value | the value into A |

**Step 2.** What a description left in A or X goes into a word of the stack element at
the moment an instruction is about to change that register: `STA ,B t` for A, `STX ,B t`
for X.

**Step 3.** The left operand is brought into A. What stands in A gives way first: the
index of the right element into a word (`STA ,B t`); a right VALUE into T for a relation
(`COPY SA DT`), into a word for `-`, `/` and MOD. Then a constant or data-element is
loaded; an element has its index put into X (it stands there, or `COPY SA DX`, or `LDX
,B t`, or the load of the data-element) and is loaded with `LDA ,X I`, or `LDT base ;
LBYT` for BYTES - with `STT ,B t` in front of the `LDT` when the right value waits in T.
For `+` and `*` with a right VALUE and a left ELEMENT the value stays in A and the
element is the operand.

**Step 4.** The right operand is used. A word element: its index into X and the
instruction itself (`ADD ,X I`, `SUB ,X I`, `MPY ,X I`; `LDT ,X I` for a relation and a
division). A BYTES element: its index into X, `LDT base`, the left value into a word
(`STA ,B t`), `LBYT`, and then `ADD ,B t`, `MPY ,B t`, `COPY CM2 SA DA ; ADD ,B t` for
`-`, or `COPY SA DT ; LDA ,B t` for a relation and a division. The left value is not
stored when it can be had again: a constant or data-element is loaded again, a value
that already lies in a word is taken from there.

The word a part was saved in is free again when the part is taken back - the word of an
index behind the `LDT base` or behind the instruction that used X - and the next save
takes the first free word.

A relation between two BYTES elements, or with one, is one "without sign" (`MLST`,
`MGRE`): a BYTES element is never negative.

## 2. Relations between two BYTES elements (EL5)

The index forms are written 0 (a data-element), 1 (`data-element + or - a constant`)
and 2 (anything else).

`sb(i) >< sa(k)`, forms 0 and 0:

```
@@ EL5 642 653
```

`sb(i) = sa(k + 1)`, 0 and 1 - the right index stands in X and is saved when the left
element needs X; its word is taken again for the left byte:

```
@@ EL5 674 710
```

`sb(i) < sa(k * 2)`, 0 and 2:

```
@@ EL5 731 745
```

`sb(i - 1) <= sa(k)`, 1 and 0:

```
@@ EL5 1046 1060
```

`sb(i - 1) >= sa(k + 1)`, 1 and 1 - both indexes are saved:

```
@@ EL5 1101 1120
```

`sb(i - 1) >< sa(k * 2)`, 1 and 2 - the left index stays in X, the right one is saved
in front of the `LDT`:

```
@@ EL5 1141 1156
```

`sb(i + j) < sa(k)`, 2 and 0:

```
@@ EL5 1244 1257
```

`sb(i + j) > sa(k + 1)`, 2 and 1:

```
@@ EL5 1300 1316
```

`sb(i + j) <= sa(k * 2)`, 2 and 2:

```
@@ EL5 1337 1356
```

`sb(i + j - 1) >< sa(k)` - the line of the chat source CHATARR, `IF inBuf(textAt + i -
1) >< myName(i - 1)` has this left side:

```
@@ EL5 1454 1470
```

## 3. A BYTES element and a value (EL5)

`sb(i) = 67`, `sb(i + j) = 70` and `sb(i) = x`: the right side needs no description.

```
@@ EL5 1662 1666
@@ EL5 1707 1715
@@ EL5 1736 1742
```

`x = sb(i)`: the data-element is loaded, lost in the `LBYT` and loaded again. `67 =
sb(i)` the same with the constant.

```
@@ EL5 1763 1771
@@ EL5 2275 2303
```

`x = sb(i + j)`: the index is described BEFORE the data-element is loaded.

```
@@ EL5 2012 2023
```

`sb(i) < x + 1`: the value goes from A to T, and T is saved round the `LDT base`. `sb(i -
1) >< x - 4` and `sb(i + j) < x + 1` the same.

```
@@ EL5 2112 2122
@@ EL5 2143 2154
@@ EL5 2175 2210
```

`x + 1 > sb(i + j)`: the value waits in a word, is loaded again when the index gives
way, and is taken from its word a second time behind the `LBYT`.

```
@@ EL5 2231 2245
```

## 4. Word elements (EL5, EL8)

`ia(i) <= ib(k)`, `ia(i + j) >= ib(k + 1)`, `ia(i - 1) = ib(k * 2)` and `ia(i - 1) >=
ib(k + 1)`:

```
@@ EL5 2324 2330
@@ EL5 2351 2362
@@ EL5 2436 2446
@@ EL5 2617 2631
```

A word element and a BYTES element, `ia(i + j) < sb(k + 1)` and `sb(i + j) > ia(k +
1)`:

```
@@ EL5 2652 2667
@@ EL5 2716 2730
```

`x < ia(k + 1)` (x is known to be in A: no load) and `x < ia(k * 2)`: the index of the
right element is described before the left operand is loaded.

```
@@ EL8 641 645
@@ EL8 666 674
```

`x + 1 < ia(k * 2)`, `ia(i - 1) < x + 1` and `ia(i + j) < x + 1`:

```
@@ EL8 743 754
@@ EL8 1071 1077
@@ EL8 1120 1130
```

## 5. + - * (EL6, EL8)

`sb(i) + sa(k)`, `sb(i + j - 1) + sa(k + 1)` and `sb(i - 1) + sa(k + 1)`:

```
@@ EL6 642 651
@@ EL6 667 704
@@ EL6 755 772
```

`sb(i) - sa(k)` is minus the right byte plus the left one; `sb(i) * sa(k)`:

```
@@ EL6 1167 1177
@@ EL6 1527 1536
```

`ia(i + j - 1) + ib(k + 1)`, `ia(i + j) - ib(k * 2)`, `ia(i - 1) * ib(k + 1)`:

```
@@ EL6 2102 2113
@@ EL6 2341 2352
@@ EL6 2602 2613
```

A constant or data-element on the left of `-`: `x - sb(i)` and `5 - sb(i)` (the left
operand is loaded, lost, and added at the end), `x - ia(k + 1)` and `x - ia(k * 2)`
(the index first):

```
@@ EL6 2700 2701
@@ EL6 2720 2723
@@ EL8 2352 2357
@@ EL8 1542 1545
@@ EL8 1563 1570
```

On the left of `+` and `*` it changes sides - `x + ia(k * 2)`, `x * ia(k + 1)`, `x *
sb(i)`:

```
@@ EL8 1606 1612
@@ EL8 1662 1665
@@ EL6 2741 2744
```

A value on the left: `x + 1 - sb(i)`, `x + 1 - sb(i + j)`, `(x + 1) * sb(i - 1)`, `(x +
1) - ia(k * 2)`:

```
@@ EL6 2762 2771
@@ EL6 3007 3022
@@ EL6 3040 3047
@@ EL8 1770 2000
```

A value on the right. `-`: it waits in a word - `sb(i + j) - (x + 1)` (a list of
address words stands in the middle), `ia(i) - (x + 1)`:

```
@@ EL6 3106 3113
@@ EL6 3125 3130
@@ EL8 2153 2160
```

`+` and `*`: the value stays in A and the element is the operand - `ia(i - 1) + (x +
1)`, `ia(i + j) * (x + 1)`, `sb(i) + (x + 1)`:

```
@@ EL8 2040 2044
@@ EL8 2101 2107
@@ EL8 2176 2204
```

## 6. / and MOD (EL6, EL8, EL9)

The left operand comes into A and is made 32 bits (`SAD SHR 20`, or `SWAP CLD SA DD`
for one that is never negative); the right one goes into T as in a relation.

`sb(i) / sa(k)`, `sb(i + j) / sa(k + 1)`, `x / ia(k + 1)`, `ia(i) / ib(k * 2)`, `(x + 1)
/ sb(i)`:

```
@@ EL6 3146 3160
@@ EL6 3176 3215
@@ EL8 2701 2706
@@ EL8 3037 3047
@@ EL8 3010 3021
```

A divisor that is worked out waits in a word: `ia(i) / (x - 60)` (x is known to be in
A), `sb(i + j) / (x - 60)`:

```
@@ EL9 642 650
@@ EL9 666 701
```

## 7. An operand that needs the register the other one's index stands in (EL9)

`sb(i - 1) + (sa(k) + 1)`: the right value needs X, so the left index is saved with
`STX`. `ia(i - 1) - (ib(k) + 1)` the same.

```
@@ EL9 1044 1057
@@ EL9 1075 1106
```

`sb(i + j) + sa(k + 1) * 2`: the left index stands in A while the index of the element
inside the right value goes into X; it is saved in front of the `LDT`, when that element
is loaded.

```
@@ EL9 1124 1140
```

`ia(i - 1) < ib(j) + 1` (a list of address words stands in front of its last two
lines) and `sb(i - 1) < sa(k) + 1` (the right value into T, the left index back from
its word, T saved round the `LDT base`):

```
@@ EL9 1411 1420
@@ EL9 1437 1440
@@ EL9 1605 1622
```

An index that is itself an element is loaded where it is used - `sb(ia(i)) =
sa(ia(k))`:

```
@@ EL9 1522 1535
```

## 8. Where the real compiler's result is not the manual's (ELA; BUGS.md nd100 D26)

A division or MOD whose dividend "can be had again" - a constant, a data-element, or a
value that already lies in a word - by a BYTES element: PLANC-100 F loads the dividend
again behind the `LBYT`, as it does for a relation. But the widening has made A the high
word of the dividend by then, so the division is of another number. `x / sb(i)` with 70
and 67:

```
@@ ELA 641 650
```

`100 / sb(i)` and `x MOD sb(i - 1)`:

```
@@ ELA 716 725
@@ ELA 743 754
```

The real program prints 3, 0, 33, 70, 0, 1 for `x / sb(i)`, `x / sb(i + j)`, `100 /
sb(i)`, `x MOD sb(i - 1)`, `x / sa(k + 1)` and `(x + 1) / sb(i + j)`; the quotients and
the remainder are 1, 1, 1, 4, 1, 1 (`tests/oracle100/ELA.manual`). The manual gives a
division its quotient, so ours keeps the widened A in a word like any other value -
which is what PLANC-100 F itself writes for `(x + 1) / sb(i)` in section 6 - and the
object of ELA differs for good.

## 9. A second word for an address on a list (EL6)

Found on the way, and built in `pool_first` / `pool_aim` of
`src/planc/be-nd100/emit100_regs.inc` (`byte-rules.md` 2). The word with the address of `r`
stands first in the list at 1637:

```
@@ EL6 1635 1647
```

Behind `r` that list held the words of the two calls of the `OUTPUT` in front (`5UTI4`,
`5ERET`), which used older words and were left out. 127 words on, `LDA I r` takes the
word at 1637 - and puts a second word for `r` on the list all the same, which the next
store takes:

```
@@ EL6 2036 2036
@@ EL6 2045 2065
```

In the first count of the routine the two words left out still take their places, so
the way from 1637 to the instruction is 129 words there, and more than 127 means a new
word; the instruction is aimed with the addresses that are written, in which the old
word is in reach. Probe N100A has the same instruction 127 words behind its word in the
FIRST list of the program, where no word was left out, and no second word (1072, the
list at 1105). The same rule closes `BUGS.md` nd100 D11: `c < 3 =: p` of probe DB3 takes
the word 122 back although its list wrote a second one - nine jumps on A between them
were two words each in the first count.

## 10. Limits

- The rule is used when the right operand is an array element, or the left one is and
  the right one a value that has to be worked out. A right operand that is a constant
  or a data-element needs no description; the code is the same.
- An operand that holds a call, and a record component as an operand, go the ways they
  went before; neither was measured beside an element with a described index.
- Relations, `+`, `-`, `*`, `/` and MOD of 16-bit values. AND, OR and XOR between
  elements were not measured.
- EL7 has the same lines with parameters, locals and a BYTES parameter: the same code
  with `,B` places (it is on the gate's list; no lines of it are quoted here).
