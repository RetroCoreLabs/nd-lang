# Where BYTES lies when its lowest index is odd, and where an exported array points

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/DA6`, `DA10`
(BYTES of the module), `MX1` + `MX2` (a module that exports arrays and one that imports
them), `ELB` and `ELC`; DA10 and MX are written by `tools/oracle/probes100/genp9.py`, ELB
and ELC by `genp8.py`. The listing lines are copied out of the linker's `LIST-BRF-CODE`
by `tools/oracle/gendoc100.py` from `tools/oracle/doc-templates/place-patterns.tpl`.
All of it is built and on the `must` list of the gate. It closes two points of
`BUGS.md` nd100 D13 and extends `data-patterns.md` 2.7 and `module-patterns.md` 2.

## 1. The rule: the byte of index k is byte k counted from a word

A BYTES element is read and written with `LBYT` / `SBYT`: X the index, T a WORD address,
the address for index 0. So a BYTES data-element takes the words from the one that
holds the byte of its lowest index to the one with its highest, and when the lowest
index is odd ONE UNUSED BYTE stands in front of the first element. With two dimensions
the index is the one both make together, "first * length of the second + second".

| declaration | lowest index | words | the word for index 0 |
|---|---|---|---|
| `b1(1:4)` | 1 | 3 | the first word |
| `b3(3:3)` | 3 | 1 | one word in front |
| `BYTES ARRAY : c2(1:3, 1:4)` | 5 | 7 | two words in front |
| `BYTES ARRAY : b2(1:16, 1:16)` | 17 | 129 | 8 words in front |
| `BYTES ARRAY : b4(2:3, 0:3)` | 8 | 4 | 4 words in front (no unused byte) |

The data area of DA10 - `m1`, `b1(1:4)`, `m2`, `b6(1:3) := 'xyz'` (the x in the LOW
byte of its first word), `m3`, `c2(1:3, 1:4)`, `m4`, `c3(0:1, 1:3)`, `m5`, `b7(3:7)`:

```
@@ DA10 456 511
```

Built in the front end (`fe_bytes_pad` in `src/planc/fe/layout.inc`: the size of a
data-element of the module and where its start value begins, for the ND-100 only) and
in `bytes_index0` of `src/planc/be-nd100/emit100_data.inc` (the word for index 0). The
descriptor of such BYTES as an argument or in `OUTPUT` has its real bounds: `SAA 4 ;
COPY SA DD ; SAA 1 ; LDT * ; STF` for `b1(1:4)`.

Refused: BYTES with a NEGATIVE odd lowest index (a warning of PLANC-100 F, `NEGATIVE
BOUND ILLEGAL`). Not measured, and laid out as before: such BYTES as a component of a
record or declared in a routine (both are refused for the ND-100 for other reasons).

## 2. The entry of an exported array is the word for index 0 - also for INTEGER4 and BYTES

The whole head of MX2, which exports `INTEGER4 ARRAY : lfour(1:16)`, `BYTES ARRAY :
btwo(1:16, 1:16)`, `bthree(1:3, 0:2)`, `bfour(2:3, 0:3)`, `BYTES : bone(1:4)`, `INTEGER4
ARRAY : nfour(-1:2)` and `BYTES ARRAY : bfive(0:1, 1:3)`:

```
@@ MX2 1 266
```

| declaration | first word | ENTR at | rule |
|---|---|---|---|
| `INTEGER4 ARRAY : lfour(1:16)` | 1 | 177777 | first word - 2 * lowest index |
| `BYTES ARRAY : btwo(1:16, 1:16)` | 41 | 31 | lowest index 17: 8 words in front |
| `BYTES ARRAY : bthree(1:3, 0:2)` | 242 | 241 | lowest index 3: 1 word in front |
| `BYTES ARRAY : bfour(2:3, 0:3)` | 247 | 243 | lowest index 8: 4 words in front |
| `BYTES : bone(1:4)` | 253 | 253 | lowest index 1: the first word, no SRL |
| `INTEGER4 ARRAY : nfour(-1:2)` | 256 | 260 | first word + 2 |
| `BYTES ARRAY : bfive(0:1, 1:3)` | 266 | 266 | lowest index 1: no SRL |

The chat server CHATSV has the same in its real object: `memberMagic(1:16)` at 23 with
`ENTR` at 21, `memberName(1:16, 1:16)` at 66 with `ENTR` at 56 (`mod_entry_shift` in
`src/planc/be-nd100/emit100_mod.inc`). Still refused: an exported array of RECORDS with index 0
away from its first element (not measured).

## 3. A store into an element: the value's index in X, the place's index worked out (ELB)

The one order `store-patterns.md` section 6 left out. `sb(i - 1) =: sa(i * 5)`: the
index of the value stays in X while the index of the place is worked out, and is saved
with `STX` only if that needs X (the second form, `sb(i - 1) =: sa(ia(k) * 2)`, is in
the probe):

```
@@ ELB 642 653
```

## 4. A parameter or local that X holds is loaded from X (ELC)

`1 =: ia(n) ; n + 5 =: m` with the local `n`: `COPY SX DA`, as for a data-element of the
module (`store-patterns.md` 5). It was the last word in which the chat source CHATVT
differed from its real object.

```
@@ ELC 612 617
```
