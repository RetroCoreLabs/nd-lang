# Arrays and BYTES inside a record behind an address, and arrays of records in a routine: what PLANC-100 F writes (E2b, E7)

Measured 2026-10-19 on the real PLANC-100 F, BRF-LINKER and PLANC-1BANK (`tools/oracle/run-probes100.sh`). Probes in
`tests/oracle100` with `NAME.diag` and `NAME.out`; the real object and program are `tests/nd100-golden/NAME.BRF` and
`.PROG`. This page finishes `record-inner-arrays-nd100-2026-10-19.md` section 5 (what was measured and not built there).

| Probe | What it has | Built |
|---|---|---|
| DRD3 | word and BYTES inside a record: pointer, record parameter, local record, constant indexes, `bp.bi(i)`, `bp.bs(i)` | yes |
| DRP1, DRP2, DRP3 | the three module probes DRD6, DRD7, DRD9 with the record behind a pointer of the module | yes |
| DRP4 | the shapes of DRD6 and DRD7 with the record a parameter (`zrec WRITE : r`) | yes |
| DRP5 | the same with the record a local of a routine | yes |
| DRP6 | values that are words of the frame (a parameter, a local), the record in the module and behind a pointer | yes |
| DRD4, DRQ2 | an element of an array of records of the module, a constant index of the record; word and BYTES, constant and variable index inside, relations, element to element | yes |
| DRQ3 | the index of the record worked out (`ar(i)`, `ar(i + 1)`, `ar(i - 1)`, `ar(j)`), a word with a constant index inside: load, store of a constant, a data-element, a sum, the constant 0, as a left and right operand | yes |
| DRQ4 | the same for BYTES | yes |
| DRQ1 | everything of DRQ2 to DRQ4 and a variable index inside the record with the index of the record worked out | yes, since 2026-11-29 (see 4) |
| DRT1 | a text moved into, and OUTPUT of, BYTES inside a record: pointer, parameter, local, constant element | yes |
| DRT2 | the same with the index of the element worked out | no (refused by name) |
| LX3 | an array of 3-word records in a routine | yes |
| LX5, LX5M | an array of records with an INTEGER4 component, in the main program (LX5) and in the module (LX5M) | yes |
| LXR1 | arrays of 2, 3 and 4-word records in a routine: loads, stores, `ra(n - 1)`, `ra(n + 1)`, element to element | yes |
| LXC | a 32-bit component of a record that is a local | yes |

## 1. The record address first, then the set-up of a record of the module (DRD3, DRP1 to DRP6)

Where a record of the module has `LDX * rec` (or `LDT * rec`), the other places have, and everything after it is the same
(`AAX k`, `AAX c`, `RADD ST DX`, `AAT k`, `LBYT`, `SBYT`, the same order of index, value and set-up):

| The record is | X | T |
|---|---|---|
| in the module | `LDX * rec` | `LDT * rec` |
| behind a pointer of the module | `LDX I ptr` | `LDT I ptr` |
| a record parameter, or a pointer in the frame | `LDX ,B d` | `LDT ,B d` |
| a local of the routine | `COPY SB DX ; AAX d` | `COPY SB DT ; AAT d` |
| an element of an array of records, constant index | `LDX * arr ; AAX n` | `LDT * arr ; AAT n` |

`d` is the B displacement of the pointer word, or of the first word of the local record; `n` the words from the address
for index 0 to the element. Every `AAX` and `AAT` is left out when its number is 0 (`d` never is; `n` is for index 0 of the
array of records). Examples (words in `NAME`, listing as the loader shows it): `bp.bi(3) =: x` is `LDX I bp ; AAX 3 ; AAX 3 ; LDA
,X 0` (DRD3); a parameter `LDX ,B -172 ; AAX 3 ; AAX 2 ; LDA ,X 0`; a local `COPY SB DX ; AAX -170 ; AAX 3 ; AAX 3 ; STA ,X
0`; BYTES behind a parameter `SAX 1 ; LDT ,B -172 ; AAT 1 ; LBYT`; in a local `SAX 2 ; COPY SB DT ; AAT -170 ; AAT 1 ; SBYT`.
`COPY SB DT` does not change A or X, so X stays remembered over it (the second descriptor of a text move has no second `LDX`,
DRT1).

A value that is a word of the frame is loaded again behind a store through X (`v =: r.bi(2) ; v + 1 =: r.bs(1)` is `STA ,X
0 ; LDA ,B v ; AAA 1`); a data-element of the module stays in A (`real-compiler-faults.md` 2.29).

## 2. An element of an array of records (DRD4, DRQ2 to DRQ4)

Constant index of the record: section 1, last row. Worked out (`ar(i)`, the record of `rs` words):
- word, load: `LDA I i ; MPY * rs ; STA ,B t ; LDT ,B t ; LDX * arr ; RADD ST DX ; AAX k ; AAX c ; LDA ,X 0` (`SHA n` for a
  record of 2, 4, 8 words; a record of one word was not probed and is refused).
- word, store of a constant or a data-element: `LDA I i ; MPY ; STA ,B t ; (value) ; LDT ,B t ; LDX * ; RADD ST DX ; AAX k ;
  AAX c ; STA ,X 0`; of a sum: the value first, `STA ,B t1`, then the index, `STA ,B t2`, `LDA ,B t1 ; LDT ,B t2 ; ...`.
- the constant 0: `LDA I i ; MPY ; LDX * ; RADD SA DX ; AAX k ; AAX c ; STZ ,X 0` (no product saved here).
- BYTES: the index inside goes into X first and again at the end: `LDA I i ; MPY ; STA ,B t ; SAX c ; LDT * arr ; LDX ,B t ;
  RADD SX DT ; AAT k ; SAX c ; LBYT`; store: the value is loaded between `STA ,B t` and the first `SAX`; the constant 0 is
  `... SAX c ; LDT * ; COPY SA DX ; RADD SX DT ; AAT k ; SAX c ; SAA 0 ; SBYT`.
- as the left or right operand the element is loaded first and the other operand added after (`ar(i).bi(3) + x` and `x +
  ar(i).bi(3)` are both `... LDA ,X 0 ; ADD I x`): the index uses A.
- A is kept behind `STA ,X` for the next store of a data-element of the module (words); not behind SBYT, and not for an
  element with a constant index (`x + ar(2).bi(j)` after `x =: ar(2).bi(i - 1)` is `LDA ,X 0 ; ADD I x`, DRQ2).

## 3. A text moved into, and OUTPUT of, BYTES inside a record (DRT1)

The descriptor of a record of the module (`SAA hi ; SWAP CLD SA DD ; LDT * rec ; AAT k ; STF ,X 11`, and `STF ,X 12` for
OUTPUT) with T from section 1: `LDT I bp ; AAT 1`, `LDT ,B -172 ; AAT 1`, `COPY SB DT ; AAT -172 ; AAT 1`, `LDT * arr ; AAT 16 ;
AAT 1`. A lowest index above 0 was not measured. Index of the element worked out (DRT2): the product first, then
`LDX ,B t ; RADD SX DT ; AAT 1 ; LDX ,B -176 ; STF ,X 11`; not built.

## 4. Not built, refused by name (BUGS.md nd100 D15)

- A variable index inside the record when the index of the record is worked out (DRQ1): the real compiler loads `LDT
  I j` twice (`real-compiler-faults.md` 2.29). Built 2026-11-29 for a word load (real code 1424-1436) and a BYTES store
  (`... LDA I x ; LDX I j ; LDT * ; LDX ,B t ; RADD SX DT ; AAT 1 ; LDX I j ; SBYT`, 1440-1452), and a word of one such
  element into another (both products first, into two words of the stack element, 1517-1540). DRT2, built the same
  day: a text into the whole BYTES of such an element works out the product before the source (`LDA I i ; MPY * ; STA
  ,B t ; (source) STF ,X 6 ; SAA 4 ; SWAP CLD SA DD ; LDT * ar ; LDX ,B t ; RADD SX DT ; AAT 1 ; LDX ,B -176 ; STF ,X
  11`, 524-544); OUTPUT of them works it out behind the format (557-571).
- An array of records element as an operand with the element's index worked out in an operator whose left side is not a data-
  element (E1, DRB3), the address of an element of an array in a routine (`ADDR(ra(1))`), a whole element copy of a routine
  array, and a record array of two dimensions in a routine: refused.
- Behind an address that is a call result: refused (`an array inside a record behind an address that is worked out`).
- A record inside a record behind an address or in a routine (`outer.inner.arr(i)`): not probed; the front end gives the old
  address form, which the back end refuses.

## 5. Arrays of records in a routine and the main program (LX3, LX5, LX5M, LXR1)

The declaration is an array of words with `rec_size / 2` words to an element: one frame word for the pointer, the elements
behind the words for waiting values, entry `COPY SB DA ; AAA 0 ; AAA -(lowest * words) ; STA ,B ptr` (the code of
`local-arrays-32bit-nd100-2026-10-19.md`). An element is reached from the pointer word: `ra(2).cb` is `LDX ,B ptr ; AAX 6 ;
STA ,X 1`; a variable index is worked out as for the module (E1) with `LDX ,B ptr` in place of `LDX * arr`. A 32-bit component
of an element with a constant index: the value first, `LDD * ; LDX ,B ptr ; AAX 3 ; STD ,X 1` (LX5, and the module LX5M the
same with `LDX *`). A word of the frame is loaded again behind a store (LXR1: `n =: ra(n - 1).cb ; ra(n + 1).cb =: x` has `LDA
,B n` twice).

## 6. A 32-bit component of a local record (LXC)

`70000 + n =: r.cl` ends at `STD ,B`: the real compiler does not load the place again (ours did, when the pair memory had no
name for it, which a component of a local record has not). A store of a 32-bit value as a statement is now the store and
nothing after it (`long_statement`); a plain data-element did not change.
