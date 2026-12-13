# Records and pointers on the ND-100: what PLANC-100 F writes

`src/planc/be-nd100/emit100_rec.inc` cites this file as "RP n". Every listing line is copied
from a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the object the real
PLANC-100 F wrote for `tests/oracle100/NAME.PLNC` (run `tools/oracle/run-probes100.sh` on
the probe; the file is `NAME/NAME.CODE` in the output directory). Addresses and words are
octal; listing addresses are one higher than load addresses. Measured 2026-10-12 on the
probes DR1 to DR7 (records and pointers), DM1 (arrays of other elements, two dimensions)
and DF1 (FORCE and addresses). The lines of an OUTPUT statement between the code lines
are left out of the blocks; the name in front of each block is the probe.

What is built is marked **built**; what is measured and not built says so and names its
`BUGS.md` entry. Nothing here was taken from the ND-500 back end.

## 1. Records

### 1.1 A record is its components, one after the other, each a whole word - built

`r2 := (5, -3, TRUE, 65, 300)` with the components INTEGER, INTEGER1, BOOLEAN, BYTE,
INTEGER is five words: an INTEGER1, a BOOLEAN and a BYTE take a whole word in a record
as they do alone. DR1:

```
465        5 STZ * 5
466   177775 BORA 170 DA
467        1 STZ * 1
470      101 STZ * 101
471      454 STZ ,B 54
```

A record with `INTEGER`, `BYTES (0:4)`, `INTEGER ARRAY (1:3)`, `INTEGER` is 8 words (1 + 3
+ 3 + 1; DR4, the area of 10B words at 474). A pointer is one word: the address of a
word. NIL is 0 (1.4). The front end takes all of this from the ND-100 row of the table in
`src/planc/fe/layout.inc`. `RECORD PACKED` was not measured (`BUGS.md` A2).

### 1.2 A component of a record of the module: through X - built

X gets the address of the record from a word of the list, and the instruction takes "X +
the number of the component's word". The first component too: there is no `LDA I` for it.
`7 =: r1.ca ; x =: r1.ce ; r1.ca =: x` (DR1):

```
512   170407 SAA 7
513    54166 LDX * 166
514     6000 STA ,X 0
515    45165 LDA I * 165
516     6004 STA ,X 4
517    46000 LDA ,X 0
520     5162 STA I * 162
```

`0 =: r1.cb` is STZ, `IF r2.cc` (a BOOLEAN) loads and jumps on A (DR1):

```
636    54043 LDX * 43
637     2001 STZ ,X 1

661    54025 LDX * 25
662    46002 LDA ,X 2
663   131004 JAZ * 4
```

### 1.3 A component as an operand - built

A component is the operand of `ADD`, `SUB`, `MPY`, `LDT` through X, and X is loaded
without touching A. `r1.ca + r2.ca =: r1.ce ; r1.ce =: x` (DR1) - note that the value
just stored is loaded again: a component is never remembered in A:

```
612    54067 LDX * 67
613    46000 LDA ,X 0
614    54072 LDX * 72
615    62000 ADD ,X 0
616    54063 LDX * 63
617     6004 STA ,X 4
620    46004 LDA ,X 4
621     5061 STA I * 61
```

The order of the operands, all from DR5 (`x` a data-element, `r1` a record):

| source | code | lines |
|---|---|---|
| `x + r1.ca` | `LDA ,X 0 ; ADD I x` - the component first, then + x | 633-634 |
| `x - r1.ca` | `LDA I x ; LDX * ; SUB ,X 0` | 642-644 |
| `x * r1.ca` | `LDX * ; LDA ,X 0 ; MPY I x` - the component first | 652-654 |
| `x / r1.ca` | `LDA I x ; SAD SHR 20 ; LDX * ; LDT ,X 0 ; RDIV ST` | 662-666 |
| `IF x < r1.ca` | `LDA I x ; LDX * ; LDT ,X 0 ; SKP DA LST ST` | 674-677 |
| `r1.ca + x`, `r1.ca - x` | `LDX * ; LDA ,X 0 ; ADD I x` ... `LDA ,X 0 ; SUB I x` | 710-715 |
| `IF r1.ca > x` | `LDX * ; LDA ,X 0 ; LDT I x ; SKP DT LST SA` | 723-726 |
| `(x + 1) * r1.cb` | `LDA I x ; AAA 1 ; LDX * ; MPY ,X 1` | 764-767 |
| `r1.ca + r1.cb * r1.cc` | `LDX * ; LDA ,X 1 ; MPY ,X 2 ; ADD ,X 0` - the right side first | 775-1000 |

These are the rules of an array element as an operand (`data-patterns.md` 2.8), with one
more: a component on the left of `+` and something worked out on the right.

### 1.4 Pointers: ADDR, IND, NIL, a component behind a pointer - built

`ADDR(r1) =: rp ; 5 =: rp.ca ; 6 =: rp.cc ; rp.cc =: x` (DR2): the address of a
data-element is a word of the list, loaded with `LDA *`; behind a pointer of the module X
gets the pointer with `LDX I`:

```
510    44166 LDA * 166
511     5166 STA I * 166
512   170405 SAA 5
513    55164 LDX I * 164
514     6000 STA ,X 0
515   170406 SAA 6
516     6002 STA ,X 2
517    46002 LDA ,X 2
520     5160 STA I * 160
```

`rp =: rq ; rq.cc =: y`: A is known to hold `rq`, so X is taken from A (DR2):

```
623    45054 LDA I * 54
624     5063 STA I * 63
625   146157 COPY SA DX
626    46002 LDA ,X 2
627     5061 STA I * 61
```

`NIL =: rq ; IF rq = NIL` (DR2) - NIL is 0, the store is STZ and the test a jump on A:

```
644     1043 STZ I * 43
645    45042 LDA I * 42
646   131404 JAF * 4
```

`ADDR(x) =: ip ; 9 =: IND(ip)` and `ADDR(r1.cc) =: ip ; IND(ip) =: y` (DR2): the address
of a component is the address of the record and `AAA`:

```
730    44350 LDA * - 30
731     5114 STA I * 114
732   170411 SAA 11
733    55112 LDX I * 112
734     6000 STA ,X 0

771    44305 LDA * - 73
772   172402 AAA 2
773     5052 STA I * 52
774   146157 COPY SA DX
775    46000 LDA ,X 0
776     5312 STA I * - 66
```

A pointer that is an element of an array goes straight into X: `IND(pa(i)) + 1 =: j`
(DM1) and `9 =: IND(pa(i))` (DR7):

```
1032   55321 LDX I * - 57
1033   57044 LDX ,X I * 44
1034   46000 LDA ,X 0
1035  172401 AAA 1
1036    5316 STA I * - 62

1101  170411 SAA 11
1102   55024 LDX I * 24
1103   57022 LDX ,X I * 22
1104    6000 STA ,X 0
```

### 1.5 Record parameters, in-values and out-values - built

A record parameter is ONE word, the address of the record, WRITE or not; nothing is
copied back. `suma(r1)` and `seta(r2, 20)` (DR3):

```
616    44161 LDA * 161
617    54602 LDX ,B - 176
620     6006 STA ,X 6
621   135157 JPL I * 157
622   135157 JPL I * 157

640    44145 LDA * 145
641    54602 LDX ,B - 176
642     6006 STA ,X 6
643   170424 SAA 24
644     6007 STA ,X 7
645   135141 JPL I * 141
646   135133 JPL I * 133
```

Inside the routine the parameter is a pointer in the stack element. Its FIRST word is
taken indirect through that word, without X; the others through X. `r.ca + r.cc RETURN`
(DR3) and, with `p` a pointer parameter, `p.cb =: k ; p.ca =: m ; p.ca =: k ; p.ca =: m ;
p.ca + p.cb =: k ; 0 =: p.ca ; 0 =: p.cb` (DR5) - the first word is `I ,B` also while X
holds the pointer:

```
471    45606 LDA I ,B - 172
472    54606 LDX ,B - 172
473    62002 ADD ,X 2

520    54606 LDX ,B - 172
521    46001 LDA ,X 1
522     4611 STA ,B - 167
523    45606 LDA I ,B - 172
524     4612 STA ,B - 166
525    45606 LDA I ,B - 172
526     4611 STA ,B - 167
527    45606 LDA I ,B - 172
530     4612 STA ,B - 166
531    45606 LDA I ,B - 172
532    62001 ADD ,X 1
533     4611 STA ,B - 167
534     1606 STZ I ,B - 172
535     2001 STZ ,X 1
```

A record in-value is its address in A; a routine `prec,INTEGER` stores it into its value
word and takes X from A: `@.cb RETURN` (DR3). With the first component it is `LDA I ,B`
(DR5):

```
562     4606 STA ,B - 172
563   146157 COPY SA DX
564    46001 LDA ,X 1

576     4606 STA ,B - 172
577    45606 LDA I ,B - 172
```

A record out-value is the address of the record: `lr RETURN` with `lr` a local record is
"B + its displacement" (DR3), and the caller copies the record from there (1.7):

```
552   146135 COPY SB DA
553   172610 AAA - 170
```

A record that is a LOCAL of a routine lies in place among the locals (DR3 `lrec`: `v` at
B -172, `r` at -171, the value word at -170, `lr` at -167 to -165, `k` at -164), and its
components are plain words of the stack element:

```
526    44606 LDA ,B - 172
527     4611 STA ,B - 167
530    54607 LDX ,B - 171
531    46002 LDA ,X 2
532     4612 STA ,B - 166
533    44611 LDA ,B - 167
534    60612 ADD ,B - 166
535     4614 STA ,B - 164
```

But the register memory does not know them: `l3.a3 =: k ; l3.a3 + 1 =: m ; 5 =: l3.b3 ;
l3.b3 =: k` loads every time (DR7), where two plain locals would not:

```
537    44616 LDA ,B - 162
540     4621 STA ,B - 157
541    44616 LDA ,B - 162
542   172401 AAA 1
543     4622 STA ,B - 156
544   170405 SAA 5
545     4617 STA ,B - 161
546    44617 LDA ,B - 161
547     4621 STA ,B - 157
```

### 1.6 X is remembered - built

The real compiler does not load X again while it holds the same record or pointer. It
is kept over loads and stores of other data-elements (1.2), over a store through the
pointer itself (1.5, DR5 534-535) and over an IF: `IF r1.ca > 0 THEN 1 =: r1.cb ENDIF ;
r1.cc =: x` (DR5):

```
737    54054 LDX * 54
740    46000 LDA ,X 0
741   143050 SKP LST SA
742   124003 JMP * 3
743   170401 SAA 1
744     6001 STA ,X 1
745    46002 LDA ,X 2
746     5044 STA I * 44
```

After a call (an OUTPUT too) X is loaded again (DR1 535). The back end does not keep
this in step line by line: it reads the lines written since the load and asks of each
whether it can change X (`rec_x_holds` in `emit100_rec.inc`). Not measured: X over a
loop.

### 1.7 A record stored into a record - the measured shapes built

One, two or three words go through A, A and D, or T, A and D (DR6, DR2):

```
657    45150 LDA I * 150
660     5154 STA I * 154
661    25147 LDD I * 147
662    21153 STD I * 153

1015   35261 LDF I * - 117
1016   31270 STF I * - 110
```

A record behind a pointer, and the record a routine gave back (DR2, DR7, DR3, DR6):

```
1036   55241 LDX I * - 137
1037   36000 LDF ,X 0
1040   31246 STF I * - 132

762    55067 LDX I * 67
763    36000 LDF ,X 0
764    55066 LDX I * 66
765    32000 STF ,X 0

764   146157 COPY SA DX
765    36000 LDF ,X 0
766    31017 STF I * 17

1006  146157 COPY SA DX
1007   26000 LDD ,X 0
1010   21025 STD I * 25
```

A record parameter and a local record, one to three words: indirect through the
parameter's word (DR7 `cp`: `s1 =: l1 ; s2 =: l2 ; s3 =: l3 ; l3 =: d3`):

```
527    45606 LDA I ,B - 172
530     4613 STA ,B - 165
531    25607 LDD I ,B - 171
532    20614 STD ,B - 164
533    35610 LDF I ,B - 170
534    30616 STF ,B - 162
535    34616 LDF ,B - 162
536    31611 STF I ,B - 167
```

Four and five words between a parameter and a local: X gets the parameter, three words
go with LDF / STF, the rest with LDA / STA or LDD / STD (DR6 `cp`, DR7 `cp5`):

```
567    54606 LDX ,B - 172
570    36000 LDF ,X 0
571    30610 STF ,B - 170
572    46003 LDA ,X 3
573     4613 STA ,B - 165
574    54607 LDX ,B - 171
575    34610 LDF ,B - 170
576    32000 STF ,X 0
577    44613 LDA ,B - 165
600     6003 STA ,X 3

572    54606 LDX ,B - 172
573    36000 LDF ,X 0
574    30611 STF ,B - 167
575    26003 LDD ,X 3
576    20614 STD ,B - 164
577    54607 LDX ,B - 171
600    34611 LDF ,B - 167
601    32000 STF ,X 0
602    24614 LDD ,B - 164
603    22003 STD ,X 3
```

Four words or more between two records of the module: a loop over X from the last word
down. `JPC` adds 1 to X and jumps while X is not negative, so with `AAX - 2` in front X
goes down by one each round. `p4 =: q4` (4 words) and `p9 =: q9` (22 words) (DR6):

```
663   171403 SAX 3
664    47145 LDA ,X I * 145
665     7151 STA ,X I * 151
666   173776 AAX - 2
667   132375 JPC * - 3

675   171425 SAX 25
676    47135 LDA ,X I * 135
677     7141 STA ,X I * 141
700   173776 AAX - 2
701   132375 JPC * - 3
```

With one side behind a pointer of the module the pointer first goes into a word of the
stack element: `IND(pp) =: q4 ; q4 =: IND(pp)` (DR6):

```
736    45107 LDA I * 107
737     4606 STA ,B - 172
740   171403 SAX 3
741    47606 LDA ,X I ,B - 172
742     7074 STA ,X I * 74
743   173776 AAX - 2
744   132375 JPC * - 3
745    45100 LDA I * 100
746     4606 STA ,B - 172
747   171403 SAX 3
750    47066 LDA ,X I * 66
751     7606 STA ,X I ,B - 172
752   173776 AAX - 2
753   132375 JPC * - 3
```

Refused, because no probe had it (`BUGS.md` nd100 D15): four words or more in any other
pairing (two locals, a parameter and a record of the module, two pointers, the record a
routine gave back); six words or more with a parameter or a local; more than 128 words.

## 2. Arrays of other elements, two dimensions

### 2.1 Every element but a BYTE is a whole word - built

DM1, load addresses: `INTEGER1 ARRAY : ba(-2:2)` is five words (511-515), `INTEGER2 ARRAY
: ha(0:4)` five (516-522), `BOOLEAN ARRAY : fa(1:3)` three (from 523), `INTEGER POINTER
ARRAY : pa(0:2)` three (from 526), `INTEGER4 ARRAY : la(1:3)` six (from 531). The
elements are reached like those of an INTEGER array: `ba(-2) =: x`, `TRUE =: fa(2) ; IF
fa(j)`, `ADDR(x) =: pa(1)` (DM1):

```
700   171776 SAX - 2
701    47057 LDA ,X I * 57
702     5045 STA I * 45

1003  170401 SAA 1
1004  171402 SAX 2
1005    7070 STA ,X I * 70
1006   55346 LDX I * - 32
1007   47066 LDA ,X I * 66
1010  131003 JAZ * 3

1027   44320 LDA * - 60
1030  171401 SAX 1
1031    7046 STA ,X I * 46
```

Elements of an INTEGER4 array are 32-bit values and refused with those.

### 2.2 Two dimensions: first * length of the second + second, in one word - built

`m(0:2,0:3)`: `7 =: m(1,2)` has the index worked out by the compiler; `m(i,j) + 1 =:
m(j,i)` multiplies by 4 with a shift (DM1):

```
556   170407 SAA 7
557   171406 SAX 6
560     7166 STA ,X I * 166
561   171406 SAX 6
562    47164 LDA ,X I * 164
563     5164 STA I * 164

604    45147 LDA I * 147
605   154402 SHA 2
606    61146 ADD I * 146
607   146157 COPY SA DX
610    47136 LDA ,X I * 136
611   172401 AAA 1
612     4606 STA ,B - 172
613    45141 LDA I * 141
614   154402 SHA 2
615    61136 ADD I * 136
616     4607 STA ,B - 171
617    44606 LDA ,B - 172
620    54607 LDX ,B - 171
621     7125 STA ,X I * 125
```

`m1(1:3,1:4)`: the address word is the one for index (0,0), so `x =: m1(3,4)` is index
20B and `m1(i + 2,j + 2) =: x` is (DM1):

```
641    45106 LDA I * 106
642   171420 SAX 20
643     7113 STA ,X I * 113
644    45107 LDA I * 107
645   172402 AAA 2
646   154402 SHA 2
647     4606 STA ,B - 172
650    45104 LDA I * 104
651   172402 AAA 2
652    60606 ADD ,B - 172
653   146157 COPY SA DX
654    47102 LDA ,X I * 102
655     5072 STA I * 72
```

Not measured: a second dimension whose length is no power of two (the multiplication is
then `MPY` through a word, as for an array of records, 3.1); `MAXINDEX(m,2)` is a
constant (DM1 1053).

## 3. Measured (BUGS.md nd100 D15): 3.1 is built since 2026-10-18, 3.2 to 3.4 since 2026-10-19 (for a record of the module; behind a pointer, a parameter, a local record and in an array of records: measured in `docs/measurements/record-inner-arrays-nd100-2026-10-19.md`, not built)

### 3.1 An array of records (BUILT, E1)

Built in `emit100_rec.inc` (`rec_elem_parse`, `rec_velem_*`); the rules, the sizes and the
probes DRA1 to DRC3 are in `docs/measurements/record-arrays-nd100-2026-10-18.md`. The listing
lines below are from DR4.

`prec ARRAY : ra(1:4)` with three words to a record (DR4). The word of the list holds the
address for index 0. A constant index is `AAX`, another index is multiplied by the size
of the record and added to X with `RADD SA DX` (146057B) - or, when A holds the value to
store, from T with `RADD ST DX` (146067B):

```
524   170405 SAA 5
525    54167 LDX * 167
526   173406 AAX 6
527     6001 STA ,X 1
530    54164 LDX * 164
531   173406 AAX 6
532    46001 LDA ,X 1
533     5162 STA I * 162

552    45143 LDA I * 143
553   172401 AAA 1
554     4606 STA ,B - 172
555    45144 LDA I * 144
556   120144 MPY * 144
557     4607 STA ,B - 171
560    44606 LDA ,B - 172
561    50607 LDT ,B - 171
562    54132 LDX * 132
563   146067 RADD ST DX
564     6002 STA ,X 2
565    45134 LDA I * 134
566   120135 MPY * 135
567    54125 LDX * 125
570   146057 RADD SA DX
571    46002 LDA ,X 2
572     5123 STA I * 123
```

`ADDR(ra(i)) =: rp` and a record element stored into another, `ra(1) =: ra(4)` (DR4):

```
651    45050 LDA I * 50
652   120056 MPY * 56
653     4606 STA ,B - 172
654    44040 LDA * 40
655    60606 ADD ,B - 172
656     5053 STA I * 53

1071  171403 SAX 3
1072   37222 LDF ,X I * - 156
1073  171414 SAX 14
1074   33220 STF ,X I * - 160
```

### 3.2 An array inside a record (BUILT for a record of the module, E2)

All forms, with the probes DRD1, DRD6, DRD9: `docs/measurements/record-inner-arrays-nd100-2026-10-19.md`
sections 1 and 2. `b1.bi(2)` with `bi(1:3)` at word 4 of the record: X gets the address of the record,
`AAX` the word of the array less its lowest index, then the index (DR4); with an index
that is no constant it comes from T:

```
756   170407 SAA 7
757    54354 LDX * - 24
760   173403 AAX 3
761   173402 AAX 2
762     6000 STA ,X 0
763    54350 LDX * - 30
764   173403 AAX 3
765   173402 AAX 2
766    46000 LDA ,X 0
767    54344 LDX * - 34
770    62007 ADD ,X 7
771     5324 STA I * - 54

1006   45307 LDA I * - 71
1007   51312 LDT I * - 66
1010   54323 LDX * - 55
1011  173403 AAX 3
1012  146067 RADD ST DX
1013    6000 STA ,X 0
1014   51305 LDT I * - 73
1015   54316 LDX * - 62
1016  173403 AAX 3
1017  146067 RADD ST DX
1020   46000 LDA ,X 0
1021    5274 STA I * - 104
```

### 3.3 BYTES inside a record (BUILT for a record of the module, E2)

T gets the address of the record and `AAT` the word of the BYTES: `#A =: b1.bs(1) ;
b1.bs(1) =: x` (DR4):

```
701   170501 SAA 101
702   171401 SAX 1
703    50030 LDT * 30
704   173001 AAT 1
705   142600 SBYT
706   171401 SAX 1
707    50024 LDT * 24
710   173001 AAT 1
711   142200 LBYT
```

### 3.4 A text moved into BYTES: the library routine 5MOVE (BUILT for BYTES inside a record of the module, E2: DRD5)

`'abcde' =: b1.bs` (DR4): the descriptor of the source at X+6, the descriptor of the
target at X+11B, a pair of words (1, 1) in A and D, and `JPL I (5MOVE` with its error
exit. What the pair says was not measured.

```
1036  170404 SAA 4
1037  144151 SWAP CLD SA DD
1040   50041 LDT * 41
1041   54602 LDX ,B - 176
1042   32006 STF ,X 6
1043  170404 SAA 4
1044  144151 SWAP CLD SA DD
1045   50266 LDT * - 112
1046  173001 AAT 1
1047   32011 STF ,X 11
1050   24032 LDD * 32
1051  135033 JPL I * 33
1052  135246 JPL I * - 132
```

## 4. FORCE and the address of an array element

### 4.1 FORCE between a pointer and an INTEGER does nothing - built

`ADDR(x) FORCE INTEGER =: y ; ADDR(x) =: ip ; ip FORCE INTEGER =: x` (DF1): the word as
it is; with `ip` in A the second store is a store and nothing else:

```
634    44073 LDA * 73
635     5075 STA I * 75
636    44071 LDA * 71
637     5100 STA I * 100
640     5067 STA I * 67
```

### 4.2 The address of an array element with a constant index - built

A word array: the address for index 0 and `AAA`; a component of a record the same (DF1):

```
656    44063 LDA * 63
657   172402 AAA 2
660     5047 STA I * 47
661    44060 LDA * 60
662   172404 AAA 4
663     5047 STA I * 47

701    44042 LDA * 42
702     5025 STA I * 25
703    44040 LDA * 40
704   172401 AAA 1
705     5025 STA I * 25
```

A BYTES element: the address of the WORD the byte lies in. The index goes into T, is
halved there, and is added to the word address - the compiler does not work the constant
out, index 0 is written the same way. `ADDR(s(0))`, `ADDR(s(3))`, and `ADDR(buf(0))` with
`buf` a BYTES parameter (DF1):

```
536   171000 SAT 0
537   154077 SHT SHR 1
540    44166 LDA * 166
541   146065 RADD ST DA
542     5165 STA I * 165

612   171003 SAT 3
613   154077 SHT SHR 1
614    44112 LDA * 112
615   146065 RADD ST DA
616     5114 STA I * 114

500   171000 SAT 0
501   154077 SHT SHR 1
502    44606 LDA ,B - 172
503   146065 RADD ST DA
```

So `ADDR(s(2))` and `ADDR(s(3))` are the same address: the probe prints 1 for both
differences from `ADDR(s(0))`. This is the shape the chat sources use (`ADDR(buf(0))
FORCE xrAddr`). Not measured, refused: an index that is no constant; index 0 of a word
array.

## 5. IND(p).component and a pointer that is a component (round thirteen; BUGS.md nd100 D16)

**The reading of IND with brackets (measured on PLANC-100 F and on PLANC-500 G, the same
answers; probes IP1, DP2, DP3).** `IND(rp).cb` is `(IND(rp)).cb`: the component of the record
the pointer points at. `IND(r).pc` with `r` a RECORD (not a pointer) is an error in both
compilers, `ILLEGAL DATA TYPE "ONE"` with the name of the record type - it is NOT
`IND(r.pc)`. `IND r.pc` without brackets is still `IND(r.pc)`. The parser reads the operand
of IND alone when a bracket follows it and applies what comes after to the result (`parse.c`,
the `IND` branch of the one-operand routines; `tests/oracle/dcl/IND01` to `IND03`).

**A component of the record that a pointer COMPONENT points at** (probes DP4 to DP8, the
real object): the pointer component goes straight into X, with no A:

```
r.pc.v =: x       LDX * r ; LDX ,X 0 ; LDA ,X 0 ; STA I x          DP5 512-515
rp.pc.v =: x      LDX I rp ; LDX ,X 0 ; LDA ,X 0                   DP6 512-514
x =: rp.pc.v      LDA I x ; LDX I rp ; LDX ,X 0 ; STA ,X 0         DP7 512-515
IND(r.pc).v, IND(rp.pc).v    the same (DP4, DP8)
```

The record or the pointer of the first step is ALWAYS loaded: X is not reused when it held
the record from the statement before (DP5: `ADDR r =: rp` had just used it), and A is not
used when it held the pointer (DP6: `STA I rp` had just stored it; the single-step form
`rp.cb` of DR2 does use A, `COPY SA DX`). Built (`rec_chain` in `emit100_rec.inc`) for a
record of the module and a pointer of the module as the first step; a pointer in the stack
element as the first step and a longer chain are not measured and stay refused.

