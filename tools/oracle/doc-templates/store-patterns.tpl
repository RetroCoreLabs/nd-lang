# A store into an element on the ND-100: one rule for every order

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/EL3` (BYTES)
and `EL4` (word arrays); the listing lines are copied out of the linker's `LIST-BRF-CODE`
by `tools/oracle/gendoc100.py` from `tools/oracle/doc-templates/store-patterns.tpl`.
Built in `elem_store` (`src/planc/be-nd100/emit100_data.inc`). It replaces the table of shapes
in `data-patterns.md` 2.9, 2.12 and 2.13: every shape there comes out of the rule below.

## 1. The rule

Each part is first only DESCRIBED, in the order written - the value, then the index of
the place:

| the part | what is written when it is described |
|---|---|
| a constant, a data-element | nothing |
| an element or a place whose index is a constant or a data-element | nothing |
| an index `data-element + or - a constant` | the index into X: `LDX ; AAX` |
| any other index | the index into A |
| any other value | the value into A |

Then the value is brought into A, then the index of the place into X, then the store
(`STA ,X I`, or `LDT ; SBYT` for BYTES). Whatever a description left in A or X is put
into a word of the stack element at the moment something else needs that register - `STA
,B t` for A, `STX ,B t` for X - and taken from there with `LDX ,B t` or `LDA ,B t`. It
is the model of `long-patterns.md` section 8 for 16-bit values.

## 2. BYTES (EL3)

`#A =: sa(i + j)` - the index waits in a word while the constant is loaded - and `1 =:
sa(2 + i)`:

```
@@ EL3 622 630
@@ EL3 651 657
```

`x + 60 =: sa(i * 2)` and `x + 70 =: sa(j + k + 9)`: value and index both wait.

```
@@ EL3 637 650
@@ EL3 1012 1024
```

`sb(i + j) =: sa(i)`: the index of the value stands in A and goes to X with `COPY SA DX`.

```
@@ EL3 660 667
```

`sb(i + j) =: sa(k - 1)`: the index of the place is in X when the value needs X, so it
is saved with `STX`. (The first line is the load of `i` from X, section 4.)

```
@@ EL3 670 702
```

`sb(i + j) =: sa(i * 5)`: both indexes need A.

```
@@ EL3 703 716
```

`sb(i) + 1 =: sa(i + 9)` and `ia(i) + 80 =: sa(i + 10)`: a value that is worked out
stays in A; X still holds i, so the index is `AAX` alone in the first.

```
@@ EL3 717 725
@@ EL3 726 733
```

`sb(i - 1) =: sa(i + 11)`: two indexes that go into X, both saved (a list of address
words stands between the two halves):

```
@@ EL3 734 744
@@ EL3 761 763
```

`sb(j + k - 1) =: sa(k + 10)` - the loop of the chat source CHATARR, `inBuf(textAt + i -
1) =: myMachine(i - 1)` - and `sb(j) =: sa(j + k + 8)`:

```
@@ EL3 764 777
@@ EL3 1000 1011
```

An index that is a division: `digits(v MOD 10) =: sa(k + 13)`, `digits(v / 10) =: sa(i
+ j + 13)`.

```
@@ EL3 1025 1042
@@ EL3 1043 1061
```

## 3. Word arrays (EL4): the same orders

`7 =: ia(i + k)`, `sb(i) =: ia(i + 10)` and `ib(j + k - 1) =: ia(k + 10)`:

```
@@ EL4 603 610
@@ EL4 663 672
@@ EL4 705 716
```

## 4. The constant 0 is apart

The index goes into X by whatever form it has - `COPY SA DX` for one that was worked
out - and then `STZ ,X I`, or `LDT ; SAA 0 ; SBYT` for BYTES: `0 =: sa(i + k)` (EL3), `0
=: ia(i + j)` (EL4).

```
@@ EL3 631 636
@@ EL4 577 602
```

## 5. A data-element that X holds is loaded from X

`#. =: sa(i) ; i + 65 =: sb(i)` in a FOR over i: `i` is loaded with `COPY SX DA`, and
the next use of `i` as an index loads X AGAIN, though the machine's X still holds it
(`eval` in `emit100.c`, `idx_x_holds` in `emit100_idx.inc`):

```
@@ EL3 560 570
```

## 6. Measured, not built

- An element whose index is `data-element + or - a constant` stored into an element
  whose index needs A (`sb(i - 1) =: sa(i * 5)`): no probe; refused by name.
- A relation between two BYTES elements, `IF inBuf(textAt + i - 1) >< myName(i - 1)`:
  the real code describes both sides first (`LDA ,B ; ADD ,B ; AAA - 1` for the left
  index, `LDX ,B ; AAX - 1` for the right), saves X with `STX`, loads the left byte
  (`COPY SA DX ; LDT * ; LBYT`), takes X back, loads the base of the right (`LDT *`),
  puts the left byte into a word (`STA ,B`) only in front of the second `LBYT`, and
  compares with `COPY SA DT ; LDA ,B ; SKP DA UEQ ST` (the real object of CHATARR,
  listing 1732-1752). Ours works the left side out, saves it, then the right: correct
  and two words shorter. It is the next difference of CHATARR (`BUGS.md` nd100 D24).
