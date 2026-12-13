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
1          17 BEG *** new BRF - unit ***
1          32 LONG
1          16 ENTR GV
1           1 LF 7 STZ * 7
2          16 ENTR GW
2           1 LF 0 STZ *
3          16 ENTR GARR
3          11 AFL 5
10         16 ENTR GBS
10         24 LNF 4
10      60542 ADD ,B 142
11      61544 ADD I ,B 144
12      62546 ADD ,X ,B 146
13          3 STZ * 3
```

The name stands at the place of the data-element; `priv` has no group. Where the
data-elements lie is the same as without EXPORT.

### 1.2 A routine: an ENTR group at its first word

MA2, `ROUTINE VOID, INTEGER (INTEGER) : addone(n)`:

```
14         16 ENTR ADDONE
14         24 LNF 6
14     146547 COPY AD1 SL DX
15     135005 JPL I * 5
16          0 STZ *
17      44606 LDA ,B - 172
20     172401 AAA 1
21     135002 JPL I * 2
22         20 REF 5ENTR
23         20 REF 5LEAV
24          6 AFR 2,16
24         16 ENTR SETIT
24         24 LNF 7
24     146547 COPY AD1 SL DX
```

### 1.3 Inside its own module an exported name is like any other

`self` (exported) calls itself with `JPL *`, reads the exported `sv` through `LR 21` and
the exported array `hi10(10:12)` through a word with the address of index 0 (`LR 177767`:
ten words in front of word 1); `user` calls `self` through `LR 31` (MD2):

```
31         16 ENTR SELF
31         24 LNF 20
31     146547 COPY AD1 SL DX
32     135017 JPL I * 17
33          0 STZ *
34      44606 LDA ,B - 172
35     131403 JAF * 3
36      45014 LDA I * 14
37     135014 JPL I * 14
40      44606 LDA ,B - 172
41     172777 AAA - 1
42      54602 LDX ,B - 176
43       6006 STA ,X 6
44     134365 JPL * - 13
45     135007 JPL I * 7
46     171412 SAX 12
47      63006 ADD ,X I * 6
50     135003 JPL I * 3
51         20 REF 5ENTR
52          2 LR 21
53         20 REF 5LEAV
54         20 REF 5ERET
55          2 LR 177767
56          6 AFR 2,33
56         16 ENTR USER
56         24 LNF 13
56     146547 COPY AD1 SL DX
57     135012 JPL I * 12
60          0 STZ *
61     170402 SAA 2
62      54602 LDX ,B - 176
63       6006 STA ,X 6
64     135006 JPL I * 6
65     135006 JPL I * 6
66     171777 SAX - 1
67      63005 ADD ,X I * 5
70     135005 JPL I * 5
71         20 REF 5ENTR
72          2 LR 31
73         20 REF 5ERET
74          2 LR 25
75         20 REF 5LEAV
76          6 AFR 1,60
76         16 ENTR SETP
76         24 LNF 11
76     146547 COPY AD1 SL DX
```

### 1.4 A main module may export too

`EXPORT shared, dbl` in the module with the main program (MB1): the ENTR groups stand at
the data-element and at the routine, the eight zero words and MAIN follow as always.

```
456        16 ENTR SHARED
456        24 LNF 3
456         5 STZ * 5
457         0 STZ *
460         0 STZ *
461        16 ENTR DBL
461        24 LNF 6
461    146547 COPY AD1 SL DX
462    135005 JPL I * 5
463         0 STZ *
464     44606 LDA ,B - 172
465    154401 SHA 1
466    135002 JPL I * 2
467        20 REF 5ENTR
470        20 REF 5LEAV
471         6 AFR 2,463
471        11 AFL 10
501        14 MAIN MAIN
501        24 LNF 3
501    171400 SAX 0
```

## 2. The entry of an exported array is the address of index 0 - built

A module that imports an array reaches element i as "the name + i" (section 4.2). So the
exporting module gives the name the address its index 0 WOULD have: when that is not the
first word of the array, the ENTR stands between two SRL groups - the first sets the
load address to that place, the second sets it back (MD2):

```
1          17 BEG *** new BRF - unit ***
1          32 LONG
1          12 SRL 177767
177767     16 ENTR HI10
177767     12 SRL 1
1          24 LNF 3
1           1 STZ * 1
2           2 STZ * 2
3           3 STZ * 3
4          12 SRL 3
3          16 ENTR BT2
3          12 SRL 4
4          24 LNF 3
4       61544 ADD I ,B 144
5       62546 ADD ,X ,B 146
6       63550 ADD ,X I ,B 150
7          16 ENTR REC1
7          11 AFL 3
12         12 SRL 6
6          16 ENTR M2D
6          12 SRL 12
12         11 AFL 6
20         16 ENTR PTR
20          1 LF 0 STZ *
21         16 ENTR SV
21          1 LF 4 STZ * 4
22         16 ENTR GQ
22          1 LF 0 STZ *
23         12 SRL 25
25         16 ENTR NEG
25         12 SRL 23
23         24 LNF 4
23          5 STZ * 5
24          6 STZ * 6
25          7 STZ * 7
26         10 STZ * 10
27         16 ENTR BT0
27         24 LNF 2
27      73570 AND ,X I ,B 170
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
1          17 BEG *** new BRF - unit ***
1          32 LONG
1          16 ENTR LONGERN
1           1 LF 13 STZ * 13
714        20 REF LONGERN
```

`PROGRAM : longprogram` (MN1): the linker's map has `LONGPRO....465`.

```
466        14 MAIN LONGPRO
```

Two names of one module that are the same in their first seven characters are one name
for the loader. PLANC-100 F compiles it with no message and the BRF loader says
`Redefinition. First applies` (`docs/measurements/export-names-2026-10-19.md`); its object was
not compared, and ours refuses the module (`mod_check_names`, `BUGS.md` PE1). A name with `ALIAS` and a name with a character that is no letter
or digit were not measured either and are refused.

## 4. IMPORT - built

### 4.1 The same instructions, with a REF group as the word of the list

An imported data-element takes no room. The instruction is the one for a data-element
of the module, and the word of the list it goes through is a REF group with the name
where a data-element of the module has an LR group. `OUTPUT(1,'I8',gv) ; gv + 1 =: gw ;
... addone(gw) =: k` (MA1; the lines of the OUTPUT statements left out):

```
506     45162 LDA I * 162
513     45155 LDA I * 155
514    172401 AAA 1
515      5156 STA I * 156
532     45141 LDA I * 141
533     54602 LDX ,B - 176
534      6006 STA ,X 6
535    135140 JPL I * 140
536    135134 JPL I * 134
537      5137 STA I * 137
666        20 REF 5INIT
667         2 LR 0
670        20 REF GV
671        20 REF 5UTI4
672        20 REF 5ERET
673        20 REF GW
674         2 LR 0
675        20 REF ADDONE
```

A call of an imported routine is `JPL I` through `REF name`, with `JPL I (5ERET` behind
it like every call.

### 4.2 Arrays and BYTES: the name is the address of index 0

`hi10(11) =: k` with `IMPORT (INTEGER ARRAY : hi10(10:12))`, `bt2(3) =: k` with `IMPORT
(BYTES : bt2(2:7))`, `neg(-2) =: k` with `neg(-2:1)`, `9 =: m2d(2,3)` with
`m2d(1:2,1:3)` (MD1):

```
545    171413 SAX 13
546     47133 LDA ,X I * 133
547      5123 STA I * 123
613    171403 SAX 3
614     50070 LDT * 70
615    142200 LBYT
756    171776 SAX - 2
757     47120 LDA ,X I * 120
725    170411 SAA 11
726    171411 SAX 11
727      7145 STA ,X I * 145
701        20 REF HI10
704        20 REF BT2
1077       20 REF NEG
1074       20 REF M2D
```

An imported array as an argument: the three words are the name, the lowest and the
highest index - `usearr(tab)` with `IMPORT (INTEGER ARRAY : tab(2:6))` (MB1):

```
523    170406 SAA 6
524    146151 COPY SA DD
525    170402 SAA 2
526     50151 LDT * 151
527     54602 LDX ,B - 176
530     32006 STF ,X 6
531    135151 JPL I * 151
532    135151 JPL I * 151
677        20 REF TAB
```

`OUTPUT(1,'A',gbs)` with `IMPORT (BYTES : gbs(0:5))` (MA1):

```
714    170405 SAA 5
715    144151 SWAP CLD SA DD
716     50047 LDT * 47
717     32012 STF ,X 12
765        20 REF GBS
```

### 4.3 An imported record, and ADDR of an imported data-element - measured, not built

`7 =: rec1.cb ; rec1.cb + 1 =: rec1.cc ; rec1.cc =: k` with `IMPORT (rt : rec1)`, then
`ADDR(rec1) =: ptr ; ptr.cb =: k` and `ADDR(xv) =: ip ; IND(ip) + 1 =: k` (MR1):

```
477    170407 SAA 7
500     54070 LDX * 70
501      6001 STA ,X 1
502     46001 LDA ,X 1
503    172401 AAA 1
504      6002 STA ,X 2
505     46002 LDA ,X 2
506      5063 STA I * 63
523     44045 LDA * 45
524      5051 STA I * 51
525    146157 COPY SA DX
526     46001 LDA ,X 1
527      5042 STA I * 42
544     44033 LDA * 33
545      5033 STA I * 33
546    146157 COPY SA DX
547     46000 LDA ,X 0
550    172401 AAA 1
551      5020 STA I * 20
570        20 REF REC1
575        20 REF PTR
577        20 REF XV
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
500     45170 LDA I * 170
501      5170 STA I * 170
502    172401 AAA 1
503      5167 STA I * 167
520     45152 LDA I * 152
521    154760 SAD SHR 20
522     51146 LDT I * 146
523    141660 RDIV ST
524      5152 STA I * 152
525    146065 RADD ST DA
526      5151 STA I * 151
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
1          17 BEG *** new BRF - unit ***
1          32 LONG
1          16 ENTR LONGERN
1           1 LF 13 STZ * 13
2          12 SRL 0
0          16 ENTR TAB
0          12 SRL 2
2          11 AFL 5
7          16 ENTR FLAG
7           1 LF 1 STZ * 1
10         16 ENTR USEARR
10         24 LNF 10
10     146547 COPY AD1 SL DX
11     135007 JPL I * 7
12          0 STZ *
13      54607 LDX ,B - 171
14      47606 LDA ,X I ,B - 172
15      54610 LDX ,B - 170
16      63606 ADD ,X I ,B - 172
17     135002 JPL I * 2
20         20 REF 5ENTR
21         20 REF 5LEAV
22          6 AFR 4,12
22         16 ENTR BUMP
22         24 LNF 20
22     146547 COPY AD1 SL DX
23     135017 JPL I * 17
24          0 STZ *
25      45016 LDA I * 16
26      54602 LDX ,B - 176
27       6006 STA ,X 6
30     135014 JPL I * 14
31     135014 JPL I * 14
32       5011 STA I * 11
33      45013 LDA I * 13
34     172401 AAA 1
35       5011 STA I * 11
36      45011 LDA I * 11
37     174405 BSET BCM 0 DA
40       5007 STA I * 7
41     135007 JPL I * 7
42         20 REF 5ENTR
43         20 REF SHARED
44         20 REF DBL
45         20 REF 5ERET
46          2 LR 1
47          2 LR 7
50         20 REF 5LEAV
51          6 AFR 0,24
51         21 END checksum : 127316
51         23 EOF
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
