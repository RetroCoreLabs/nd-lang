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
622     45125 LDA I * 125
623     61131 ADD I * 131
624      4606 STA ,B - 172
625    170501 SAA 101
626     54606 LDX ,B - 172
627     50121 LDT * 121
630    142600 SBYT
651    170402 SAA 2
652     61075 ADD I * 75
653      4606 STA ,B - 172
654    170401 SAA 1
655     54606 LDX ,B - 172
656     50072 LDT * 72
657    142600 SBYT
```

`x + 60 =: sa(i * 2)` and `x + 70 =: sa(j + k + 9)`: value and index both wait.

```
637     45117 LDA I * 117
640    172474 AAA 74
641      4606 STA ,B - 172
642     45105 LDA I * 105
643    154401 SHA 1
644      4607 STA ,B - 171
645     44606 LDA ,B - 172
646     54607 LDX ,B - 171
647     50101 LDT * 101
650    142600 SBYT
1012    45344 LDA I * - 34
1013   172506 AAA 106
1014     4606 STA ,B - 172
1015    45337 LDA I * - 41
1016    61337 ADD I * - 41
1017   172411 AAA 11
1020     4607 STA ,B - 171
1021    44606 LDA ,B - 172
1022    54607 LDX ,B - 171
1023    50325 LDT * - 53
1024   142600 SBYT
```

`sb(i + j) =: sa(i)`: the index of the value stands in A and goes to X with `COPY SA DX`.

```
660     45067 LDA I * 67
661     61073 ADD I * 73
662    146157 COPY SA DX
663     50066 LDT * 66
664    142200 LBYT
665     55062 LDX I * 62
666     50062 LDT * 62
667    142600 SBYT
```

`sb(i + j) =: sa(k - 1)`: the index of the place is in X when the value needs X, so it
is saved with `STX`. (The first line is the load of `i` from X, section 4.)

```
670    146175 COPY SX DA
671     61063 ADD I * 63
672     55063 LDX I * 63
673    173777 AAX - 1
674     14606 STX ,B - 172
675    146157 COPY SA DX
676     50053 LDT * 53
677    142200 LBYT
700     54606 LDX ,B - 172
701     50047 LDT * 47
702    142600 SBYT
```

`sb(i + j) =: sa(i * 5)`: both indexes need A.

```
703     45044 LDA I * 44
704     61050 ADD I * 50
705      4606 STA ,B - 172
706     45041 LDA I * 41
707    120051 MPY * 51
710      4607 STA ,B - 171
711     54606 LDX ,B - 172
712     50037 LDT * 37
713    142200 LBYT
714     54607 LDX ,B - 171
715     50033 LDT * 33
716    142600 SBYT
```

`sb(i) + 1 =: sa(i + 9)` and `ia(i) + 80 =: sa(i + 10)`: a value that is worked out
stays in A; X still holds i, so the index is `AAX` alone in the first.

```
717     55030 LDX I * 30
720     50031 LDT * 31
721    142200 LBYT
722    172401 AAA 1
723    173411 AAX 11
724     50024 LDT * 24
725    142600 SBYT
726     55021 LDX I * 21
727     47024 LDA ,X I * 24
730    172520 AAA 120
731    173412 AAX 12
732     50016 LDT * 16
733    142600 SBYT
```

`sb(i - 1) =: sa(i + 11)`: two indexes that go into X, both saved (a list of address
words stands between the two halves):

```
734     55013 LDX I * 13
735    173777 AAX - 1
736     14606 STX ,B - 172
737     55010 LDX I * 10
740    173413 AAX 13
741     14607 STX ,B - 171
742     54606 LDX ,B - 172
743     50006 LDT * 6
744    142200 LBYT
761     54607 LDX ,B - 171
762     50366 LDT * - 12
763    142600 SBYT
```

`sb(j + k - 1) =: sa(k + 10)` - the loop of the chat source CHATARR, `inBuf(textAt + i -
1) =: myMachine(i - 1)` - and `sb(j) =: sa(j + k + 8)`:

```
764     45370 LDA I * - 10
765     61370 ADD I * - 10
766    172777 AAA - 1
767     55366 LDX I * - 12
770    173412 AAX 12
771     14606 STX ,B - 172
772    146157 COPY SA DX
773     50356 LDT * - 22
774    142200 LBYT
775     54606 LDX ,B - 172
776     50352 LDT * - 26
777    142600 SBYT
1000    45354 LDA I * - 24
1001    61354 ADD I * - 24
1002   172410 AAA 10
1003     4606 STA ,B - 172
1004    55350 LDX I * - 30
1005    50344 LDT * - 34
1006   142200 LBYT
1007    54606 LDX ,B - 172
1010    50340 LDT * - 40
1011   142600 SBYT
```

An index that is a division: `digits(v MOD 10) =: sa(k + 13)`, `digits(v / 10) =: sa(i
+ j + 13)`.

```
1025    45332 LDA I * - 46
1026   154760 SAD SHR 20
1027   171012 SAT 12
1030   141660 RDIV ST
1031   146115 COPY SD DA
1032    55323 LDX I * - 55
1033   173415 AAX 15
1034    14606 STX ,B - 172
1035   146157 COPY SA DX
1036    50077 LDT * 77
1037   142200 LBYT
1040    54606 LDX ,B - 172
1041    50307 LDT * - 71
1042   142600 SBYT
1043    45314 LDA I * - 64
1044   154760 SAD SHR 20
1045   171012 SAT 12
1046   141660 RDIV ST
1047     4606 STA ,B - 172
1050    45277 LDA I * - 101
1051    61303 ADD I * - 75
1052   172415 AAA 15
1053     4607 STA ,B - 171
1054    54606 LDX ,B - 172
1055    50060 LDT * 60
1056   142200 LBYT
1057    54607 LDX ,B - 171
1060    50270 LDT * - 110
1061   142600 SBYT
```

## 3. Word arrays (EL4): the same orders

`7 =: ia(i + k)`, `sb(i) =: ia(i + 10)` and `ib(j + k - 1) =: ia(k + 10)`:

```
603     45131 LDA I * 131
604     61135 ADD I * 135
605      4606 STA ,B - 172
606    170407 SAA 7
607     54606 LDX ,B - 172
610      7125 STA ,X I * 125
663     55051 LDX I * 51
664    173412 AAX 12
665     14606 STX ,B - 172
666     55046 LDX I * 46
667     50056 LDT * 56
670    142200 LBYT
671     54606 LDX ,B - 172
672      7043 STA ,X I * 43
705     45033 LDA I * 33
706     61033 ADD I * 33
707    172777 AAA - 1
710     55031 LDX I * 31
711    173412 AAX 12
712     14606 STX ,B - 172
713    146157 COPY SA DX
714     47023 LDA ,X I * 23
715     54606 LDX ,B - 172
716      7017 STA ,X I * 17
```

## 4. The constant 0 is apart

The index goes into X by whatever form it has - `COPY SA DX` for one that was worked
out - and then `STZ ,X I`, or `LDT ; SAA 0 ; SBYT` for BYTES: `0 =: sa(i + k)` (EL3), `0
=: ia(i + j)` (EL4).

```
631     45116 LDA I * 116
632     61123 ADD I * 123
633    146157 COPY SA DX
634     50114 LDT * 114
635    170400 SAA 0
636    142600 SBYT
577     45135 LDA I * 135
600     61140 ADD I * 140
601    146157 COPY SA DX
602      3133 STZ ,X I * 133
```

## 5. A data-element that X holds is loaded from X

`#. =: sa(i) ; i + 65 =: sb(i)` in a FOR over i: `i` is loaded with `COPY SX DA`, and
the next use of `i` as an index loads X AGAIN, though the machine's X still holds it
(`eval` in `emit100.c`, `idx_x_holds` in `emit100_idx.inc`):

```
560    170456 SAA 56
561     55166 LDX I * 166
562     50166 LDT * 166
563    142600 SBYT
564    146175 COPY SX DA
565    172501 AAA 101
566     55161 LDX I * 161
567     50162 LDT * 162
570    142600 SBYT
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
