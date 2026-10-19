# Arrays and BYTES inside a record on the ND-100: what the real PLANC-100 F does (E2)

Measured 2026-10-19 on the real PLANC-100 F, the real BRF-LINKER and the real PLANC-1BANK library
(`tools/oracle/run-probes100.sh`). Probes in `tests/oracle100`, each with `NAME.diag` and `NAME.out`; the
real object and program are `tests/nd100-golden/NAME.BRF` and `.PROG`.

| Probe | What it has | Built |
|---|---|---|
| DR4 | the first probe of the lot: an array of records, a record with BYTES and an INTEGER array, a text moved into the BYTES, OUTPUT of them | yes |
| DRD1 | `INTEGER ARRAY : bi(1:3)` in a record of the module: constant index, data-element, `i - 1`, operands | yes |
| DRD2 | `BYTES : bs(0:4)` in a record of the module: constant index, data-element, `#A`, byte to byte | yes |
| DRD3 | the same behind a pointer, as a record parameter, in a local record | built later the same day (E2b) |
| DRD4 | the same in an element of an array of records | built later the same day (E2b) |
| DRD5 | `'abcde' =: b1.bs` and `OUTPUT(1,'A5',b1.bs)` | yes |
| DRD6 | arrays with lowest index 0 and 2, at offset 0 and behind a word; every store and operand form | yes |
| DRD7 | BYTES at offset 0 and behind a word; stores, `i - 1`, relations | yes |
| DRD8 | the relation `sb(i) >< sa(2)` on plain BYTES (no record), the same shape as DRD7 | yes |
| DRD9 | stores and loads with the index `i + 1` and `i - 1` | yes |
| DRD10 | BYTES with an odd lowest index in a record | yes |

All "yes" probes give the real object word for word (e2e_nd100 compares object and program file).

The component is reached from the address of the RECORD: the array does not have a word of its own in the
list of address words (an array of the module has one). `k` below is the number of words from the record
to where index 0 of the array would lie: (words in front of the component) minus (the lowest index; for
BYTES half of it, and an odd lowest index has the unused byte in front, section 2).

## 1. Word elements (DRD1, DRD6, DRD9, DR4 760-771)

| Index | Code | Probe |
|---|---|---|
| a constant | `LDX * rec ; AAX k ; AAX index` - each AAX is left out when it is 0; no combined AAX | DR4 760-761, DRD6 545-547 |
| a data-element `i` | `LDT I i ; LDX * rec ; AAX k ; RADD ST DX` | DRD1 537-540, DRD6 541-543 |
| `i + c`, `i - c` | `LDX I i ; AAX c ; STX ,B t ; LDT ,B t ; LDX * rec ; AAX k ; RADD ST DX` | DRD1 604-612, DRD9 |

Then `LDA ,X 0`, `STA ,X 0`, `STZ ,X 0`, or the operand instruction (`ADD ,X 0`, `SUB ,X 0`, `LDT ,X 0`). The
component itself is the element, so the displacement of the instruction is 0.

- Nothing in the set-up writes A. A left side that waits in A stays there: `x + b1.bi(i)` with x just stored
  is `LDT I i ; LDX * ; RADD ST DX ; ADD ,X 0`, and `x - b1.bi(i)` the same with `SUB` (DRD6 714-724).
- A STORE: the value first and then the set-up, so `x + 1 =: z1.za(i)` is `LDA I x ; AAA 1 ; LDT I i ; LDX *
  ; RADD ST DX ; STA ,X 0`. With the index `i + 1` the index is described FIRST and the value is loaded
  between the `AAX` and the `STX`: `x =: z1.zc(i + 1)` is `LDX I i ; AAX 1 ; LDA I x ; STX ,B t ; LDT ,B t ;
  ... STA ,X 0` (DRD6 565-575, DRD9 542-552). A worked-out value (`x + 1`) is worked out FIRST, then the
  index (DRD9 530-541).
- The constant 0 is `STZ ,X 0` for every index (DRD6 544, 550, DRD9 527). In an ARRAY OF RECORDS it is `SAA 0 ;
  STA` (E1, DRB2): the two are different in the real compiler.
- Behind a store of a data-element A still holds it (`x =: z1.zc(i - 1)` after `x =: z1.zc(i + 1)` has no
  second `LDA I x`, DRD6 576-605), the same as for an array of records.
- An element stored into an element, both with an index `i +/- c`: both indexes are described first and
  each waits in a word of the stack element, then the source is reached from the first word and loaded and
  the place from the second and stored: `LDX I i ; AAX 1 ; STX ,B t1 ; LDX I i ; AAX -1 ; STX ,B t2 ; LDT ,B
  t1 ; LDX * ; AAX k ; RADD ST DX ; LDA ,X 0 ; LDT ,B t2 ; LDX * ; AAX k ; RADD ST DX ; STA ,X 0` (DRD9
  600-617). Built for this pair only.
- An element as the right operand while A holds a left side, with any of the three indexes: `z1.za(i) +
  z1.za(j)` is `LDT I i ; LDX * ; RADD ST DX ; LDA ,X 0 ; LDT I j ; LDX * ; RADD ST DX ; ADD ,X 0` (DRD6).

## 2. BYTES (DRD2, DRD7, DRD10, DR4 701-711)

The same as BYTES of the module, with the address of the RECORD in T and `AAT k` behind it (no `AAT` when k
is 0): `#A =: b1.bs(1)` is `SAA 101 ; SAX 1 ; LDT * rec ; AAT 1 ; SBYT`; `y1.yc(i) =: y1.ya(j)` is `LDX I i ;
LDT * ; AAT 4 ; LBYT ; LDX I j ; LDT * ; SBYT` (ya at word 0: no AAT). Every rule of the BYTES of the module
(the index in X, X remembered as holding `i`, the constant 0 stored last, the value waiting in a word in
front of the `LBYT`) holds unchanged.

BYTES with an odd lowest index have the one unused byte in front inside a record too: a record of `oa`
(INTEGER), `ob` (BYTES (1:4)) and `oc` (INTEGER) has `oa` at word 0, `ob` at words 1 to 3 and `oc` at word 4
(DRD10: `o1.oc` is `STA ,X 4`, `o1.ob(2)` is `SAX 2 ; LDT * ; AAT 1 ; SBYT`). The front end had `oc` one word
too low (3); fixed in `src/fe/layout.inc` (`layout_record`).

## 3. A relation with a BYTES element on the right (DRD8, DRD7)

A left side that is worked out and a BYTES element on the right (index without A): the left side waits in a
word of the stack element between the base in T and the `LBYT`:

```
IF sb(i) >< sa(2)    LDX I i ; LDT * ; LBYT ; SAX 2 ; LDT * ; STA ,B t ; LBYT ; COPY SA DT ; LDA ,B t ;
                     SKP DA UEQ ST                                              DRD8 520-531
```

`=` and `<` the same (DRD8 535-563). Ours stored A before the index (`STA ,B t ; SAX 2 ; LDT * ; LBYT`); this
is the same rule as `x * 2 + s(i)` (emit100_data.inc, `add_bytes_elem`).

## 4. A text moved into BYTES inside a record, OUTPUT of them (DRD5, DR4)

The descriptor of a BYTES inside a record: the highest index into D, T the address of the record, `AAT k`,
then `STF`:

```
'abcde' =: b1.bs   SAA 4 ; SWAP CLD SA DD ; LDT * text ; LDX ,B -176 ; STF ,X 6 ;
                   SAA 4 ; SWAP CLD SA DD ; LDT * rec ; AAT 1 ; STF ,X 11 ; LDD * (1, 1) ;
                   JPL I (5MOVE ; JPL I (5ERET                                   DRD5 501-515
OUTPUT(1,'A5',b1.bs)   SAA 1 ; LDX ,B -176 ; STA ,X 6 ; SAA 1 ; SWAP CLD SA DD ; LDT * ; STF ,X 7 ;
                   SAA 4 ; SWAP CLD SA DD ; LDT * rec ; AAT 1 ; STF ,X 12 ; JPL I (5UTBY       DRD5 516-533
```

The second `STF` has no second `LDX`: `AAT` changes T alone.

## 5. Measured here, built later the same day (E2b)

Built, with more probes, in `record-inner-arrays-behind-addresses-nd100-2026-10-19.md`. What this section recorded when it was measured:

- **Behind a pointer, a record parameter, a local record (DRD3).** The record address comes from the
  pointer: `bp.bi(3) =: x` is `LDX I bp ; AAX 3 ; AAX 3 ; LDA ,X 0`; a record parameter `LDX ,B d ; AAX 3 ;
  AAX 2 ; LDA ,X 0`; a local record `COPY SB DX ; AAX -d ; AAX 3 ; AAX 3 ; STA ,X 0`. BYTES: `SAX 1 ; LDT ,B d
  ; AAT 1 ; LBYT` (parameter), `SAX 2 ; COPY SB DT ; AAT -d ; AAT 1 ; SBYT` (local), `LDX I i ; LDT I bp ;
  AAT 1 ; SBYT` (pointer). The front end hands these over as an address that is worked out (IRX_AT over
  an ADD), not as an element; the back end refuses them (`the address of this (an array element, a
  component behind a pointer ...)`, `a store into this kind of record component ...`).
- **In an element of an array of records (DRD4).** A constant index of the record: `LDX * ; AAX 16 ; AAX 3 ;
  AAX 2` (the element, the array in the record, the index). A worked-out index: `LDA I i ; MPY * 7 ; STA ,B
  t ; SAA 6 ; LDT ,B t ; LDX * ; RADD ST DX ; AAX 3 ; AAX 1 ; STA ,X 0` - the product is saved with `STA ,B`
  and taken back with `LDT ,B` for a LOAD too (E1's `RADD SA DX` is not used here). BYTES in such an
  element: `... SAA 7 ; SAX 1 ; LDT * rec ; LDX ,B t ; RADD SX DT ; AAT 1 ; SAX 1 ; SBYT` - the index is
  loaded into X again after `RADD SX DT` (DRD4 616-630).
- **Not probed:** a lowest index of a BYTES inside a record above 0 for a text move or OUTPUT (refused), an
  array with an index worked out in A (`b1.bi(i * 2)`), an element as an index, 32-bit elements, a
  component more than 127 words into the record.

## 6. Odd things the real compiler does here

- The same record asks for `STZ ,X 0` inside an array in a record and `SAA 0 ; STA` inside an array of
  records.
- A load with a worked-out product (array of records with an array in it) goes through `STA ,B` and `LDT ,B`,
  a load of an element of an array of records of plain INTEGERs through `RADD SA DX` (E1).
- `x - b1.bi(i)` takes no `LDA I x` when A already holds x; the compiler knows that over a `STA I x` and over a
  store through X of a data-element (rule of E1).
