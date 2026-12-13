# Modules on the ND-100: what PLANC-100 F writes for EXPORT and IMPORT

`src/planc/be-nd100/emit100_mod.inc` cites this file as "MP n". Every listing line is copied
by a script from a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the object
the real PLANC-100 F wrote for `tests/oracle100/NAME.PLNC`. Addresses and words are
octal; listing addresses are one higher than load addresses; a line whose second number
is 16, 20, 2, 11, 12 or 14 is a BRF group (ENTR, REF, LR, AFL, SRL, MAIN), any other line
is a loaded word. Measured 2026-10-12.

The probes are programs of TWO modules, a main module and a module without a main
program, compiled one by one and loaded together by the real linker:

```
tools/oracle/run-probes100.sh tests/oracle100/MA1.PLNC+tests/oracle100/MA2.PLNC
```

(`planc100-oracle.sh` takes files joined with `+` as one program: each is compiled on its
own, the linker loads them in the order given and then the library; the results of all
lie in the output directory of the first.) MA1 + MA2, MB1 + MB2, MD1 + MD2 and MN1 are
on the `must` list of the gate `e2e_nd100`: every module is the real object and the
program is the real program file. MR1 + MR2 is measured and not built (4.3).

Nothing here was taken from the ND-500 back end.

## 1. EXPORT - built

### 1.1 A data-element: an ENTR group in front of it

`EXPORT gv, gw, garr, gbs, ...` with `INTEGER : gv := 7`, `INTEGER : gw`, `INTEGER ARRAY
: garr(0:4)`, `BYTES : gbs(0:5) := 'abcdef'`, and `INTEGER : priv := 3` that is not
exported (MA2):

```
@@ MA2 1 13
```

The name stands at the place of the data-element; `priv` has no group. Where the
data-elements lie is the same as without EXPORT.

### 1.2 A routine: an ENTR group at its first word

MA2, `ROUTINE VOID, INTEGER (INTEGER) : addone(n)`:

```
@@ MA2 14 24
```

### 1.3 Inside its own module an exported name is like any other

`self` (exported) calls itself with `JPL *`, reads the exported `sv` through `LR 21` and
the exported array `hi10(10:12)` through a word with the address of index 0 (`LR 177767`:
ten words in front of word 1); `user` calls `self` through `LR 31` (MD2):

```
@@ MD2 31 76
```

### 1.4 A main module may export too

`EXPORT shared, dbl` in the module with the main program (MB1): the ENTR groups stand at
the data-element and at the routine, the eight zero words and MAIN follow as always.

```
@@ MB1 456 501
```

## 2. The entry of an exported array is the address of index 0 - built

A module that imports an array reaches element i as "the name + i" (section 4.2). So the
exporting module gives the name the address its index 0 WOULD have: when that is not the
first word of the array, the ENTR stands between two SRL groups - the first sets the
load address to that place, the second sets it back (MD2):

```
@@ MD2 1 27
```

| declaration | first word (listing) | SRL in front of ENTR | rule |
|---|---|---|---|
| `INTEGER ARRAY : hi10(10:12)` | 1 | 177767 (-9: ten words in front of word 1) | first word - lowest index |
| `BYTES : bt2(2:7)` | 4 | 3 | first word - lowest index / 2 |
| `rt : rec1` (a record) | 7 | none | - |
| `INTEGER ARRAY ARRAY : m2d(1:2,1:3)` | 12 | 6 | first word - (1 * 3 + 1) |
| `INTEGER ARRAY : neg(-2:1)` | 23 | 25 | first word + 2 |
| `BYTES : bt0(0:3)`, `garr(0:4)` (MA2) | | none | index 0 is the first element |

The linker's map of MD1 + MD2 has `HI10......1114` and `BT2.......1130` with the unit
loaded so that its listing address 1 is 1126: 1126 - 12 = 1114, and 1126 + 2 = 1130.

Measured and built since 2026-10-13 (probe MX1 + MX2; `place-patterns.md` section 2): an
exported array of INTEGER4 and BYTES with an odd distance to index 0, of one and of two
dimensions - the entry is the word index 0 lies in, as above. Not measured, and refused
(`mod_entry_shift`): an exported array of records with a lowest index other than 0.

## 3. A name is cut to seven characters - built

`EXPORT longername` (MB2) and `IMPORT (INTEGER : longername)` (MB1):

```
@@ MB2 1 1
@@ MB1 ~ REF LONGERN
```

`PROGRAM : longprogram` (MN1): the linker's map has `LONGPRO....465`.

```
@@ MN1 ~ MAIN LONGPRO
```

Two names of one module that are the same in their first seven characters are one name
for the loader. What PLANC-100 F says to that was not measured; ours refuses the module
(`mod_check_names`). A name with `ALIAS` and a name with a character that is no letter
or digit were not measured either and are refused.

## 4. IMPORT - built

### 4.1 The same instructions, with a REF group as the word of the list

An imported data-element takes no room. The instruction is the one for a data-element
of the module, and the word of the list it goes through is a REF group with the name
where a data-element of the module has an LR group. `OUTPUT(1,'I8',gv) ; gv + 1 =: gw ;
... addone(gw) =: k` (MA1; the lines of the OUTPUT statements left out):

```
@@ MA1 506 506
@@ MA1 513 515
@@ MA1 532 537
@@ MA1 666 675
```

A call of an imported routine is `JPL I` through `REF name`, with `JPL I (5ERET` behind
it like every call.

### 4.2 Arrays and BYTES: the name is the address of index 0

`hi10(11) =: k` with `IMPORT (INTEGER ARRAY : hi10(10:12))`, `bt2(3) =: k` with `IMPORT
(BYTES : bt2(2:7))`, `neg(-2) =: k` with `neg(-2:1)`, `9 =: m2d(2,3)` with
`m2d(1:2,1:3)` (MD1):

```
@@ MD1 545 547
@@ MD1 613 615
@@ MD1 756 757
@@ MD1 725 727
@@ MD1 ~ REF HI10
@@ MD1 ~ REF BT2
@@ MD1 ~ REF NEG
@@ MD1 ~ REF M2D
```

An imported array as an argument: the three words are the name, the lowest and the
highest index - `usearr(tab)` with `IMPORT (INTEGER ARRAY : tab(2:6))` (MB1):

```
@@ MB1 523 532
@@ MB1 ~ REF TAB
```

`OUTPUT(1,'A',gbs)` with `IMPORT (BYTES : gbs(0:5))` (MA1):

```
@@ MA1 714 717
@@ MA1 ~ REF GBS
```

### 4.3 An imported record, and ADDR of an imported data-element - measured, not built

`7 =: rec1.cb ; rec1.cb + 1 =: rec1.cc ; rec1.cc =: k` with `IMPORT (rt : rec1)`, then
`ADDR(rec1) =: ptr ; ptr.cb =: k` and `ADDR(xv) =: ip ; IND(ip) + 1 =: k` (MR1):

```
@@ MR1 477 506
@@ MR1 523 527
@@ MR1 544 551
@@ MR1 ~ REF REC1
@@ MR1 ~ REF PTR
@@ MR1 ~ REF XV
```

The code is that of a record of the module (`record-patterns.md` 1.2) with REF at the
word. Our front end refuses a component of an imported record and ADDR of one (`not
compiled yet: a component of something that is not a record data-element`, `ADDR of
this kind of record`) for every target, so the back end keeps both refused: `BUGS.md`
D17.

### 4.4 The register memory treats an imported data-element like one of the module

`sv =: gq ; gq + 1 =: k` has no load of gq, and `k / sv =: i ; i + sv =: j` takes sv from
T (MD1; `byte-rules.md` 1.1 and 1.10 for data-elements of the module):

```
@@ MD1 500 503
@@ MD1 520 526
```

### 4.5 An array without bounds in IMPORT is an error

`IMPORT (INTEGER ARRAY : ubt)` is `*** ERROR   - ARRAY BOUNDS MISSING "UBT"` in PLANC-100
F, as in PLANC-500 G (probe BE34 of `tests/oracle100`, lines 10 and 11 of its `.diag`;
measured again 2026-10-12 with a main module of its own). Our front end gives that
message for the ND-500 only; with `--target 100` the compiler says `not compiled yet:
IMPORT of an array without bounds` and writes nothing (`BUGS.md` D18).

## 5. A module without a main program - built

The unit is its data-elements and its routines and nothing more: no eight zero words (the
`AFL 10` in front of every main program), no MAIN group. The whole of MB2:

```
@@ MB2 1 51
```

## 6. How our tool chain writes it

| what | assembly text | BRF, by `aout2brf` |
|---|---|---|
| an exported name | `.globl _NAME` and the label `_NAME:` at the data-element or the routine | `ENTR NAME` |
| an exported array whose index 0 lies n words from its first word | also `.stabs "_NAME",0xa4,0,0,n` | `SRL place + n`, `ENTR NAME`, `SRL place` |
| an imported name | `.word _NAME` in the list | `REF NAME` |
| the program | `.globl _NAME`, `.stabs "_NAME",0x2a,0,0,0`, `_NAME:` | `MAIN NAME` |

Every name has one underscore in front, which `aout2brf` takes off: no PLANC name can
then be read as a register or an instruction by the assembler. The stab A4H is new (the
assembler cannot give a name a value that is no label: `NAME = label - 10` is a syntax
error); its rule is at `AOUT16_N_ENTRY` in `src/ndtools/brf/aout2brf.h`. The image loader of the
tests follows SRL as far as PLANC-100 F uses it (`brf_load_image` in `src/ndtools/brf/brf.c`).

## 7. Refused, each with a message that names it

A name with ALIAS; a name with a character that is no letter or digit; two names the
same in seven characters; an exported array of wide elements with index 0 away from its
first element (section 2); a component or ADDR of an imported record (4.3); STANDARD
routines; more than one module in one source file; a routine written after the main
program.
