# Arrays of records on the ND-100: what the real PLANC-100 F does (E1)

Measured 2026-10-18 on the real PLANC-100 F, the real BRF-LINKER and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`). Probes in `tests/oracle100`: DRA1 to DRA5 (record of 3 words),
DRB1 (records of 1, 2 and 4 words), DRB2 (constant index, index 0, other lowest index), DRB3 (the one
shape that is NOT built), DRC1 (records of 5, 6 and 8 words), DRC2 (records of 1 and 2 words: stores,
`ADDR`), DRC3 (a whole element stored, 1, 2 and 3 words). Each has `NAME.diag` and `NAME.out`; the real
object and program are `tests/nd100-golden/NAME.BRF` and `.PROG`. Built in
`src/be-nd100/emit100_rec.inc`. All ten built probes give the real object word for word.

An array of records of the module has ONE word in the list of address words: the address its index 0
would have (the lowest index times the size of a record taken off). A component is reached through X.

## 1. A constant index

| Source | Code | Probe |
|---|---|---|
| `5 =: ra(2).cb` (3-word record) | `SAA 5 ; LDX * ra ; AAX 6 ; STA ,X 1` | DRA1 |
| `ra(2).cb =: x` | `LDX * ra ; AAX 6 ; LDA ,X 1 ; STA I x` | DRA1 |
| `ra(1).ca + ra(2).cb` | `LDX * ; AAX 3 ; LDA ,X 0 ; LDX * ; AAX 6 ; ADD ,X 1` | DRA1 |
| `a2(11).pb`, `a2(10:12)`, 2-word record | `LDX * ; AAX 26 ; LDA ,X 1` (AAX is index times words; the lowest index is not taken off again) | DRC2 |
| `a2(0).pb`, `a2(0:5)` | `LDX * ; LDA ,X 1` - index 0 writes no `AAX` | DRB2 |
| `0 =: a3(2).cb` | `SAA 0 ; LDX * ; AAX 6 ; STA ,X 1` - no `STZ` here (a plain record has `STZ ,X`) | DRB2 |

X is loaded again for every use; the real compiler does not remember it for an element.

## 2. An index that is worked out

The index goes into A, is multiplied by the words of one record, X gets the address word and
`RADD SA DX` adds the product:

| Words in a record | Product | Probe |
|---|---|---|
| 1 | none: `LDT I i`, then `RADD ST DX` | DRB1, DRC2 |
| 2, 4, 8 | `SHA 1`, `SHA 2`, `SHA 3` | DRB1, DRC1 |
| 3, 5, 6 | `MPY * n` (the number in a word of the list, a new word every time) | DRA2, DRC1 |

A load: `LDA I i ; MPY * 3 ; LDX * ra ; RADD SA DX ; LDA ,X 2` (DRA2). The index `i - 1` or `i + 9` is
worked out first: `LDA I i ; AAA -1 ; MPY * 3 ...` (DRA3, DRC2).

A store: the product waits in a word of the stack element, the value is loaded behind it, T takes the
product back, `RADD ST DX` adds it:

```
x =: ra(i).ca        LDA I i ; MPY * 3 ; STA ,B -172 ; LDA I x ; LDT ,B -172 ;
                     LDX * ra ; RADD ST DX ; STA ,X 0                          DRA2
x + 1 =: ra(i).cc    LDA I x ; AAA 1 ; STA ,B -172 ; LDA I i ; MPY * 3 ; STA ,B -171 ;
                     LDA ,B -172 ; LDT ,B -171 ; LDX * ; RADD ST DX ; STA ,X 2   DRA2
5 =: a1(i).za        SAA 5 ; LDT I i ; LDX * ; RADD ST DX ; STA ,X 0    (1 word)  DRC2
```

A value that is a constant (0 too), a data-element or a component reached without A is loaded AFTER the
product; a sum, difference or product is worked out first and waits in the first word (DRA3: the value
`ra(i).cc + ra(2).cb`). A record of one word has no product, so nothing waits (DRC2). A value that is
anything else was not measured and is refused.

Behind a store of a data-element the register A is still known to hold it: `x =: a4(i).qc ; x =:
a1(i).za` loads x once (DRB1 637-643). Not measured for a constant or a worked-out value.

## 3. The address of an element

`ADDR(ra(2)) =: rp` is `LDA * ra ; AAA 6` (DRA4). `ADDR(ra(i)) =: rp` is `LDA I i ; MPY * 3 ; STA ,B
-172 ; LDA * ra ; ADD ,B -172` (DRA4; the same with `SHA` for a record of 2 words, DRC2). A record of one
word: `LDA * ; ADD I i` (DRC2). `rp.cc =: x` behind it is the existing pointer code (`COPY SA DX`).

## 4. A whole element stored (1, 2 or 3 words)

The source is loaded first, then the target is stored; an element is reached with `SAX n` (index times
words) and an instruction indirect through the address word: `a1(2) =: a1(3)` is `SAX 2 ; LDA ,X I * ra ;
SAX 3 ; STA ,X I * ra`. A record of the module on either side is the plain `LDA I r` / `STA I r`; `LDD`
and `LDF` for 2 and 3 words (DRC3, DRA5).

## 5. Measured and NOT built (refused by name; BUGS.md nd100 D15)

- DRB3: `a3(2).ca + a3(i).cb =: x`. The index of the RIGHT operand is worked out first and saved, then
  the left operand is loaded, T takes the product back and the add reads the element through X:
  `LDA I i ; MPY * 3 ; STA ,B -172 ; LDX * ; AAX 6 ; LDA ,X 0 ; LDT ,B -172 ; LDX * ; RADD ST DX ; ADD
  ,X 1 ; STA I x`. Ours refuses a right operand of this kind when the left one is not a constant or a
  data-element. (`x + a3(i).cb` is built and equal to the real object: DRB2.)
- Not probed, so refused: an array of records that is a local or a parameter; a record inside a record
  in an array; index 0 for `ADDR` and for a whole-element copy; a record of 16 words or more; a whole
  element of 4 words or more; a one-word record whose index is worked out and is not a data-element.

## 6. Odd things

None of these is wrong, they are what the real compiler writes: X is never remembered across two uses of
the same element; an element of index 0 has no `AAX`; zero is stored with `SAA 0 ; STA`, not `STZ`; and a
store of a data-element leaves A known to hold it (the one place where A survives a store through X).
