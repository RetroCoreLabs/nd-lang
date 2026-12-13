# 32-bit values on the ND-100: what PLANC-100 F writes

Measured 2026-10-12 and 2026-10-13 on probes of `tests/oracle100` (their real objects and
program files are in `tests/nd100-golden`): LA to LE (round four), LF to LU, the QA to QG
and the QP probes (round five). Built in `src/planc/be-nd100/emit100_long.inc`; all of them are
on the lists of the gate `e2e_nd100` and are the real compiler's object, and LA to LU
the real program file too. Every listing line here is copied by
`tools/oracle/gendoc100.py` from a `NAME.CODE` file, the real BRF-LINKER's
`LIST-BRF-CODE` of the object the real PLANC-100 F wrote (the template is
`tools/oracle/doc-templates/long-patterns.tpl`). Addresses and words are octal; listing
addresses are one higher than load addresses. Nothing here was taken from the ND-500
back end.

An INTEGER4 is two words, the high word first. It is worked on in the register pair A,D
(A the high word, D the low word); the second operand of an operator goes into the pair
L,T (L high, T low). Sections 1 to 6 show the code by construct; section 8 is the rule
that says which operand goes where, 9 what the compiler remembers, 10 to 12 the
constants, the values that are never negative and the lists of address words, 13 what
the library's division does with a divisor of 0.

## 1. Load, store, constants

`100000 =: a4 ; 5 =: b4 ; a4 =: c4` (LA): a constant is a PAIR of words in the list,
loaded with `LDD *` - also a small one, also 0 and -1 (there is no STZ and no SAA for a
32-bit place); a data-element is `LDD I` / `STD I`.

```
507     24170 LDD * 170
510     21171 STD I * 171
511     24171 LDD * 171
512     21172 STD I * 172
513     25166 LDD I * 166
514     21171 STD I * 171
```

The pairs for 100000, 5, 0 and -1:

```
677        24 LNF 2
677         1 STZ * 1
700    103240 FAD ,X I * - 140
702        24 LNF 2
702         0 STZ *
703         5 STZ * 5
722        24 LNF 176
722         0 STZ *
723         0 STZ *
1126       24 LNF 2
1126   177777 BORA 170 DX
1127   177777 BORA 170 DX
```

## 2. Add, subtract, minus

`a4 + b4 =: c4`: the RIGHT operand is loaded and moved to L,T, the left is loaded, the
low words are added and the high words with the carry (LA):

```
530     25151 LDD I * 151
531    146116 COPY SD DT
532    146154 COPY SA DL
533     25151 LDD I * 151
534    146061 RADD ST DD
535    147045 RADD ADC SL DA
536     21147 STD I * 147
```

`a4 - b4 =: c4`: the right operand is NEGATED on its way into L,T (`COPY CM2 SD DT ; COPY
ADC CM1 SA DL`), then the same addition:

```
552     25132 LDD I * 132
553    146716 COPY CM2 SD DT
554    147354 COPY ADC CM1 SA DL
555     25124 LDD I * 124
556    146061 RADD ST DD
557    147045 RADD ADC SL DA
560     21125 STD I * 125
```

A constant on the right. `a4 + 1` is `RINC DD ; RADD ADC DA`; `a4 - 1` puts -1 into T and
L (`SAT -1 ; COPY CM1 DL`); `a4 + 70000` takes the low word of the pair into T with `LDT
*`, adds the carry, and adds the high word with `ADD *`:

```
574     25105 LDD I * 105
575    146401 RINC DD
576    147005 RADD ADC DA
577     21106 STD I * 106
613    171377 SAT - 1
614    146304 COPY CM1 DL
615     25064 LDD I * 64
616    146061 RADD ST DD
617    147045 RADD ADC SL DA
620     21074 STD I * 74
634     25045 LDD I * 45
635     50062 LDT * 62
636    146061 RADD ST DD
637    147005 RADD ADC DA
640     60056 ADD * 56
641     21044 STD I * 44
```

`- a4`:

```
655     25024 LDD I * 24
656    146711 COPY CM2 SD DD
657    147355 COPY ADC CM1 SA DA
660     21025 STD I * 25
```

When the left side is worked out it WAITS in two words of the stack element (`STD ,B
-172`) while the right operand goes into L,T: `a4 + b4 - i4 =: d4`. When the right side
is worked out and the left is a data-element, the right side is negated from A,D into
L,T directly: `b4 - (a4 + i4) =: d4`:

```
772     25307 LDD I * - 71
773    146116 COPY SD DT
774    146154 COPY SA DL
775     25307 LDD I * - 71
776    146061 RADD ST DD
777    147045 RADD ADC SL DA
1000    20606 STD ,B - 172
1001    25130 LDD I * 130
1002   146716 COPY CM2 SD DT
1003   147354 COPY ADC CM1 SA DL
1004    24606 LDD ,B - 172
1005   146061 RADD ST DD
1006   147045 RADD ADC SL DA
1007    21305 STD I * - 73
1023    25256 LDD I * - 122
1024   146116 COPY SD DT
1025   146154 COPY SA DL
1026    25103 LDD I * 103
1027   146061 RADD ST DD
1030   147045 RADD ADC SL DA
1031   146716 COPY CM2 SD DT
1032   147354 COPY ADC CM1 SA DL
1033    25251 LDD I * - 127
1034   146061 RADD ST DD
1035   147045 RADD ADC SL DA
1036    21256 STD I * - 122
```

## 3. Relations

The right operand into L,T, the left into A,D, then two or three skips: the high words
with sign, the low words WITHOUT sign (MLST, MGRE). `a4 = b4`, `a4 >< b4`, `a4 < b4`, `a4
> b4`, `a4 <= b4` in that order, each followed by `1 =: v ELSE 2 =: v` and an OUTPUT (LB;
the probe has `>=`, comparisons with 0 and with constants behind these):

```
502     24170 LDD * 170
503     21171 STD I * 171
504     24171 LDD * 171
505     21172 STD I * 172
506    146116 COPY SD DT
507    146154 COPY SA DL
510     25164 LDD I * 164
511    142045 SKP DA UEQ SL
512    140061 SKP DD EQL ST
513    124004 JMP * 4
514    170401 SAA 1
515      5163 STA I * 163
516    124003 JMP * 3
517    170402 SAA 2
520      5160 STA I * 160
521    170401 SAA 1
522     54602 LDX ,B - 176
523      6006 STA ,X 6
524    170401 SAA 1
525    144151 SWAP CLD SA DD
526     50153 LDT * 153
527     32007 STF ,X 7
530     45150 LDA I * 150
531    154760 SAD SHR 20
532     22012 STD ,X 12
533    135147 JPL I * 147
534    135147 JPL I * 147
535     25142 LDD I * 142
536    146116 COPY SD DT
537    146154 COPY SA DL
540     25134 LDD I * 134
541    140045 SKP DA EQL SL
542    124003 JMP * 3
543    142061 SKP DD UEQ ST
544    124004 JMP * 4
545    170401 SAA 1
546      5132 STA I * 132
547    124003 JMP * 3
550    170402 SAA 2
551      5127 STA I * 127
552    170401 SAA 1
553     54602 LDX ,B - 176
554      6006 STA ,X 6
555    170401 SAA 1
556    144151 SWAP CLD SA DD
557     50125 LDT * 125
560     32007 STF ,X 7
561     45117 LDA I * 117
562    154760 SAD SHR 20
563     22012 STD ,X 12
564    135116 JPL I * 116
565    135116 JPL I * 116
566     25111 LDD I * 111
567    146116 COPY SD DT
570    146154 COPY SA DL
571     25103 LDD I * 103
572    141045 SKP DA GRE SL
573    124004 JMP * 4
574    142045 SKP DA UEQ SL
575    143461 SKP DD MLST ST
576    124004 JMP * 4
577    170401 SAA 1
600      5100 STA I * 100
601    124003 JMP * 3
602    170402 SAA 2
603      5075 STA I * 75
604    170401 SAA 1
605     54602 LDX ,B - 176
606      6006 STA ,X 6
607    170401 SAA 1
610    144151 SWAP CLD SA DD
611     50074 LDT * 74
612     32007 STF ,X 7
613     45065 LDA I * 65
614    154760 SAD SHR 20
615     22012 STD ,X 12
616    135064 JPL I * 64
617    135064 JPL I * 64
620     25057 LDD I * 57
621    146116 COPY SD DT
622    146154 COPY SA DL
623     25051 LDD I * 51
624    141054 SKP DL GRE SA
625    124004 JMP * 4
626    142045 SKP DA UEQ SL
627    143416 SKP DT MLST SD
630    124004 JMP * 4
631    170401 SAA 1
632      5046 STA I * 46
633    124003 JMP * 3
634    170402 SAA 2
635      5043 STA I * 43
636    170401 SAA 1
637     54602 LDX ,B - 176
640      6006 STA ,X 6
641    170401 SAA 1
642    144151 SWAP CLD SA DD
643     50043 LDT * 43
644     32007 STF ,X 7
645     45033 LDA I * 33
646    154760 SAD SHR 20
647     22012 STD ,X 12
650    135032 JPL I * 32
651    135032 JPL I * 32
652     25025 LDD I * 25
653    146116 COPY SD DT
654    146154 COPY SA DL
655     25017 LDD I * 17
656    141045 SKP DA GRE SL
657    124004 JMP * 4
660    142045 SKP DA UEQ SL
661    141416 SKP DT MGRE SD
662    124004 JMP * 4
663    170401 SAA 1
664      5014 STA I * 14
665    124022 JMP * 22
```

## 4. Multiply, divide, MOD: the library

`a4 * b4`, `a4 / b4`, `a4 MOD b4` are calls of `5IMU`, `5IDV`, `5IMOD` with the RIGHT
operand as a two-word parameter (words 6 and 7 of the new stack element) and the LEFT
operand in A,D like an in-value; the result comes back in A,D, and the word after the
call is the error exit. A constant operand is a pair from the list (`a4 * 3`, and `a4 *
2` too: there is no shift). The whole main program of LC:

```
503     24170 LDD * 170
504     21171 STD I * 171
505     24171 LDD * 171
506     21172 STD I * 172
507     54602 LDX ,B - 176
510     22006 STD ,X 6
511     25164 LDD I * 164
512    135167 JPL I * 167
513    135167 JPL I * 167
514     21167 STD I * 167
515    170401 SAA 1
516     54602 LDX ,B - 176
517      6006 STA ,X 6
520    170402 SAA 2
521    144151 SWAP CLD SA DD
522     50162 LDT * 162
523     32007 STF ,X 7
524     25157 LDD I * 157
525     22012 STD ,X 12
526    135157 JPL I * 157
527    135153 JPL I * 153
530     25150 LDD I * 150
531     54602 LDX ,B - 176
532     22006 STD ,X 6
533     25142 LDD I * 142
534    135152 JPL I * 152
535    135145 JPL I * 145
536     21145 STD I * 145
537    170401 SAA 1
540     54602 LDX ,B - 176
541      6006 STA ,X 6
542    170402 SAA 2
543    144151 SWAP CLD SA DD
544     50143 LDT * 143
545     32007 STF ,X 7
546     25135 LDD I * 135
547     22012 STD ,X 12
550    135172 JPL I * 172
551    135172 JPL I * 172
552     25126 LDD I * 126
553     54602 LDX ,B - 176
554     22006 STD ,X 6
555     25120 LDD I * 120
556    135132 JPL I * 132
557    135164 JPL I * 164
560     21123 STD I * 123
561    170401 SAA 1
562     54602 LDX ,B - 176
563      6006 STA ,X 6
564    170402 SAA 2
565    144151 SWAP CLD SA DD
566     50123 LDT * 123
567     32007 STF ,X 7
570     25113 LDD I * 113
571     22012 STD ,X 12
572    135150 JPL I * 150
573    135150 JPL I * 150
574     24116 LDD * 116
575     54602 LDX ,B - 176
576     22006 STD ,X 6
577     25076 LDD I * 76
600    135101 JPL I * 101
601    135142 JPL I * 142
602     21101 STD I * 101
603    170401 SAA 1
604     54602 LDX ,B - 176
605      6006 STA ,X 6
606    170402 SAA 2
607    144151 SWAP CLD SA DD
610     50104 LDT * 104
611     32007 STF ,X 7
612     25071 LDD I * 71
613     22012 STD ,X 12
614    135126 JPL I * 126
615    135126 JPL I * 126
616     24077 LDD * 77
617     54602 LDX ,B - 176
620     22006 STD ,X 6
621     25054 LDD I * 54
622    135064 JPL I * 64
623    135120 JPL I * 120
624     21057 STD I * 57
625    170401 SAA 1
626     54602 LDX ,B - 176
627      6006 STA ,X 6
630    170402 SAA 2
631    144151 SWAP CLD SA DD
632     50065 LDT * 65
633     32007 STF ,X 7
634     25047 LDD I * 47
635     22012 STD ,X 12
636    135104 JPL I * 104
637    135104 JPL I * 104
640     24060 LDD * 60
641     54602 LDX ,B - 176
642     22006 STD ,X 6
643     25032 LDD I * 32
644    135035 JPL I * 35
645    135076 JPL I * 76
646     21035 STD I * 35
647    170401 SAA 1
650     54602 LDX ,B - 176
651      6006 STA ,X 6
652    170402 SAA 2
653    144151 SWAP CLD SA DD
654     50046 LDT * 46
655     32007 STF ,X 7
656     25025 LDD I * 25
657     22012 STD ,X 12
660    135062 JPL I * 62
661    135062 JPL I * 62
662     24041 LDD * 41
663     54602 LDX ,B - 176
664     22006 STD ,X 6
665     25010 LDD I * 10
666    135020 JPL I * 20
667    135054 JPL I * 54
670     21013 STD I * 13
671    124034 JMP * 34
672        20 REF 5INIT
701        20 REF 5IMU
706        20 REF 5IDV
710        20 REF 5IMOD
```

`a4 / 0` prints 3: section 13.

## 5. Between 16 and 32 bits

A 16-bit value with sign becomes 32 bits with `SAD SHR 20` (A into D, the sign into A),
one that is never negative with `SWAP CLD SA DD` (A into D, zeros into A); a 32-bit
value becomes 16 bits with `COPY SD DA` (the low word). `w =: a4`, `a4 + w`, `w + a4`,
`u =: a4` (u an `INTEGER RANGE (0:65535)`), `a4 + u`, `a4 CONVERT INTEGER =: v`, `IF a4 >
w`, `OUTPUT(1,'I8',u)`, `w * w =: a4` (the multiplication is done in 16 bits, then
widened: the program prints 24464 for -300 * -300) - the whole main program of LD:

```
504     44170 LDA * 170
505      5170 STA I * 170
506    154760 SAD SHR 20
507     21167 STD I * 167
510    170401 SAA 1
511     54602 LDX ,B - 176
512      6006 STA ,X 6
513    170402 SAA 2
514    144151 SWAP CLD SA DD
515     50162 LDT * 162
516     32007 STF ,X 7
517     25157 LDD I * 157
520     22012 STD ,X 12
521    135157 JPL I * 157
522    135157 JPL I * 157
523     45152 LDA I * 152
524    154760 SAD SHR 20
525    146116 COPY SD DT
526    146154 COPY SA DL
527     25147 LDD I * 147
530    146061 RADD ST DD
531    147045 RADD ADC SL DA
532     21150 STD I * 150
533    170401 SAA 1
534     54602 LDX ,B - 176
535      6006 STA ,X 6
536    170402 SAA 2
537    144151 SWAP CLD SA DD
540     50143 LDT * 143
541     32007 STF ,X 7
542     25140 LDD I * 140
543     22012 STD ,X 12
544    135134 JPL I * 134
545    135134 JPL I * 134
546     45127 LDA I * 127
547    154760 SAD SHR 20
550    146116 COPY SD DT
551    146154 COPY SA DL
552     25124 LDD I * 124
553    146061 RADD ST DD
554    147045 RADD ADC SL DA
555     21125 STD I * 125
556    170401 SAA 1
557     54602 LDX ,B - 176
560      6006 STA ,X 6
561    170402 SAA 2
562    144151 SWAP CLD SA DD
563     50121 LDT * 121
564     32007 STF ,X 7
565     25115 LDD I * 115
566     22012 STD ,X 12
567    135177 JPL I * 177
570    135177 JPL I * 177
571     44114 LDA * 114
572      5114 STA I * 114
573    144151 SWAP CLD SA DD
574     21102 STD I * 102
575    170401 SAA 1
576     54602 LDX ,B - 176
577      6006 STA ,X 6
600    170402 SAA 2
601    144151 SWAP CLD SA DD
602     50105 LDT * 105
603     32007 STF ,X 7
604     25072 LDD I * 72
605     22012 STD ,X 12
606    135160 JPL I * 160
607    135160 JPL I * 160
610     45076 LDA I * 76
611    144151 SWAP CLD SA DD
612    146116 COPY SD DT
613    146154 COPY SA DL
614     25062 LDD I * 62
615    146061 RADD ST DD
616    147045 RADD ADC SL DA
617     21063 STD I * 63
620    170401 SAA 1
621     54602 LDX ,B - 176
622      6006 STA ,X 6
623    170402 SAA 2
624    144151 SWAP CLD SA DD
625     50063 LDT * 63
626     32007 STF ,X 7
627     25053 LDD I * 53
630     22012 STD ,X 12
631    135135 JPL I * 135
632    135135 JPL I * 135
633     24056 LDD * 56
634     21042 STD I * 42
635    146115 COPY SD DA
636      5055 STA I * 55
637    170401 SAA 1
640     54602 LDX ,B - 176
641      6006 STA ,X 6
642    170401 SAA 1
643    144151 SWAP CLD SA DD
644     50050 LDT * 50
645     32007 STF ,X 7
646     45045 LDA I * 45
647    154760 SAD SHR 20
650     22012 STD ,X 12
651    135115 JPL I * 115
652    135115 JPL I * 115
653     45022 LDA I * 22
654    154760 SAD SHR 20
655    146116 COPY SD DT
656    146154 COPY SA DL
657     25017 LDD I * 17
660    141054 SKP DL GRE SA
661    124004 JMP * 4
662    142045 SKP DA UEQ SL
663    143416 SKP DT MLST SD
664    124004 JMP * 4
665    170401 SAA 1
666      5025 STA I * 25
667    124026 JMP * 26
670    170402 SAA 2
671      5022 STA I * 22
672    124023 JMP * 23
```

`OUTPUT(1,'I8',u)` of a 16-bit number without sign (740-744) is built: `emit100.c`,
`IRS_OUTPUT_INT`; probe OU1.

## 6. Parameters, values, locals, array elements

An INTEGER4 parameter is two words of the stack element; the argument is stored with
`STD ,X k`. An INTEGER4 in-value and out-value are in A,D. A WRITE parameter is copied
back with `LDD ,X k ; STD`. An element of an `INTEGER4 ARRAY` is two words: the index
is doubled. The routines and the main program of LE:

```
471    146547 COPY AD1 SL DX
472    135012 JPL I * 12
473         0 STZ *
474     24606 LDD ,B - 172
475    146116 COPY SD DT
476    146154 COPY SA DL
477     24610 LDD ,B - 170
500    146061 RADD ST DD
501    147045 RADD ADC SL DA
502     20614 STD ,B - 164
503    135002 JPL I * 2
504        20 REF 5ENTR
505        20 REF 5LEAV
506         6 AFR 10,473
506        24 LNF 12
506    146547 COPY AD1 SL DX
507    135011 JPL I * 11
510         0 STZ *
511     20606 STD ,B - 172
512    146116 COPY SD DT
513    146154 COPY SA DL
514     24606 LDD ,B - 172
515    146061 RADD ST DD
516    147045 RADD ADC SL DA
517    135002 JPL I * 2
520        20 REF 5ENTR
521        20 REF 5LEAV
522         6 AFR 2,510
522        24 LNF 12
522    146547 COPY AD1 SL DX
523    135011 JPL I * 11
524         0 STZ *
525     24010 LDD * 10
526     20606 STD ,B - 172
527     24610 LDD ,B - 170
530    146401 RINC DD
531    147005 RADD ADC DA
532     20610 STD ,B - 170
533    135004 JPL I * 4
534        20 REF 5ENTR
535        24 LNF 2
535         1 STZ * 1
536     27721 LDD ,X I ,B - 57
537        20 REF 5LEAV
540         6 AFR 4,524
540        11 AFL 10
550        14 MAIN MAIN
550        24 LNF 3
550    171400 SAX 0
551    135155 JPL I * 155
552         0 STZ *
553         2 LR 1
554        24 LNF 152
554       455 STZ ,B 55
555         0 STZ *
556         0 STZ *
557     24150 LDD * 150
560     21151 STD I * 151
561     54602 LDX ,B - 176
562     22006 STD ,X 6
563     24147 LDD * 147
564     22010 STD ,X 10
565    135147 JPL I * 147
566    135147 JPL I * 147
567     21147 STD I * 147
570    170401 SAA 1
571     54602 LDX ,B - 176
572      6006 STA ,X 6
573    170402 SAA 2
574    144151 SWAP CLD SA DD
575     50142 LDT * 142
576     32007 STF ,X 7
577     25137 LDD I * 137
600     22012 STD ,X 12
601    135137 JPL I * 137
602    135133 JPL I * 133
603     25133 LDD I * 133
604    135135 JPL I * 135
605    135130 JPL I * 130
606     21123 STD I * 123
607    170401 SAA 1
610     54602 LDX ,B - 176
611      6006 STA ,X 6
612    170402 SAA 2
613    144151 SWAP CLD SA DD
614     50126 LDT * 126
615     32007 STF ,X 7
616     25113 LDD I * 113
617     22012 STD ,X 12
620    135120 JPL I * 120
621    135114 JPL I * 114
622     25114 LDD I * 114
623     54602 LDX ,B - 176
624     22010 STD ,X 10
625    135116 JPL I * 116
626    135107 JPL I * 107
627     54602 LDX ,B - 176
630     26006 LDD ,X 6
631     21100 STD I * 100
632     26010 LDD ,X 10
633     21103 STD I * 103
634    170401 SAA 1
635      6006 STA ,X 6
636    170402 SAA 2
637    144151 SWAP CLD SA DD
640     50104 LDT * 104
641     32007 STF ,X 7
642     25067 LDD I * 67
643     22012 STD ,X 12
644    135074 JPL I * 74
645    135070 JPL I * 70
646    170401 SAA 1
647     54602 LDX ,B - 176
650      6006 STA ,X 6
651    170402 SAA 2
652    144151 SWAP CLD SA DD
653     50072 LDT * 72
654     32007 STF ,X 7
655     25061 LDD I * 61
656     22012 STD ,X 12
657    135061 JPL I * 61
660    135055 JPL I * 55
661     25050 LDD I * 50
662    171402 SAX 2
663     23063 STD ,X I * 63
664    170402 SAA 2
665      5062 STA I * 62
666    154401 SHA 1
667      4606 STA ,B - 172
670     25046 LDD I * 46
671     54606 LDX ,B - 172
672     23054 STD ,X I * 54
673     45054 LDA I * 54
674    154401 SHA 1
675      4606 STA ,B - 172
676    171402 SAX 2
677     27047 LDD ,X I * 47
700    146116 COPY SD DT
701    146154 COPY SA DL
702     54606 LDX ,B - 172
703     27043 LDD ,X I * 43
704    146061 RADD ST DD
705    147045 RADD ADC SL DA
706    171406 SAX 6
707     23037 STD ,X I * 37
710    170401 SAA 1
711     54602 LDX ,B - 176
712      6006 STA ,X 6
713    170402 SAA 2
714    144151 SWAP CLD SA DD
715     50033 LDT * 33
716     32007 STF ,X 7
717    171406 SAX 6
720     27026 LDD ,X I * 26
721     54602 LDX ,B - 176
722     22012 STD ,X 12
723    135015 JPL I * 15
724    135011 JPL I * 11
725    135024 JPL I * 24
```

## 7. What is not measured, and what is refused

Refused by the back end, each with its own message (`BUGS.md` nd100 D20): a component
behind an address that is worked out; an element of a 32-bit array with two dimensions,
of an array declared in a routine, or with a constant index beyond 63; shifts, ABS, `**`,
AND / OR / XOR / NOT, `++` and `--` on 32-bit values; a 32-bit FOR variable; a 32-bit
WRITE parameter that is an element or a record component (probe LS: PLANC-100 F writes a
store of A,D into the stack element there that nothing reads); division and MOD of two
32-bit values the front end marks "without sign". Not measured: OUTPUT of an INTEGER4
with a format other than `I`.

## 8. Which operand goes where

Each operand of an operator is first only DESCRIBED, in the order written:

| operand | what is written for it at once |
|---|---|
| a constant, a data-element, a record component, an element with a constant index | nothing |
| an element whose index has to be worked out | the index, doubled, into A: `LDA I i ; SHA 1` |
| anything else | it is worked out; its value stands in A,D |

Then the operator says where each goes. Whatever stands in A (an index) or in A,D (a
value) at the moment something else needs A is put into the stack element first - `STA
,B t` for the index, `STD ,B t` for the value - and taken from there later. The words
for values that wait are taken by size: a single word never goes into a free pair
(`temp_get` / `slot_get` in `emit100.c`).

| operator | first, into L,T | then, into A,D |
|---|---|---|
| `a + b` | a | b |
| `a + constant` | - | a, and the constant added from the list (section 10) |
| `a - b` | the negative of b | a |
| `a rel b` | b | a |
| `a * b`, `a / b`, `a MOD b` | b is the parameter `STD ,X 6` | a |

For `+` the two sides change places first when the left one is a plain data-element or
a constant and the right one is neither. An operand that already stands in A,D goes into
L,T from there (`COPY SD DT ; COPY SA DL`) and the other one is loaded.

`(a4 + 1) + (b4 + 2)`, `(a4 + b4) - 5`, `(a4 + b4) + 5` (LQ): the left side waits only
when the right side needs A,D.

```
622     25144 LDD I * 144
623    146401 RINC DD
624    147005 RADD ADC DA
625     20612 STD ,B - 166
626     25143 LDD I * 143
627     50156 LDT * 156
630    146061 RADD ST DD
631    147005 RADD ADC DA
632    146116 COPY SD DT
633    146154 COPY SA DL
634     24612 LDD ,B - 166
635    146061 RADD ST DD
636    147045 RADD ADC SL DA
653     25113 LDD I * 113
654    146116 COPY SD DT
655    146154 COPY SA DL
656     25113 LDD I * 113
657    146061 RADD ST DD
660    147045 RADD ADC SL DA
661    171373 SAT - 5
662    146304 COPY CM1 DL
663    146061 RADD ST DD
664    147045 RADD ADC SL DA
701     25065 LDD I * 65
702    146116 COPY SD DT
703    146154 COPY SA DL
704     25065 LDD I * 65
705    146061 RADD ST DD
706    147045 RADD ADC SL DA
707     50105 LDT * 105
710    146061 RADD ST DD
711    147005 RADD ADC DA
712     21074 STD I * 74
```

`r1.c4 + la(i)` and `a4 + la(i)` (LQ): the index waits while the record component is
loaded; with a plain data-element on the left the two sides change places.

```
1077    45276 LDA I * - 102
1100   154401 SHA 1
1101     4614 STA ,B - 164
1102    54301 LDX * - 77
1103    26001 LDD ,X 1
1104   146116 COPY SD DT
1105   146154 COPY SA DL
1106    54614 LDX ,B - 164
1107    27273 LDD ,X I * - 105
1110   146061 RADD ST DD
1111   147045 RADD ADC SL DA
1112    21274 STD I * - 104
1126    45247 LDA I * - 131
1127   154401 SHA 1
1130   146157 COPY SA DX
1131    27251 LDD ,X I * - 127
1132   146116 COPY SD DT
1133   146154 COPY SA DL
1134    25232 LDD I * - 146
1135   146061 RADD ST DD
1136   147045 RADD ADC SL DA
1137    21247 STD I * - 131
```

`la(i) + la(i + 1)` (LQ): two indexes wait.

```
2036    45233 LDA I * - 145
2037   154401 SHA 1
2040     4614 STA ,B - 164
2041    45230 LDA I * - 150
2042   172401 AAA 1
2043   154401 SHA 1
2044     4615 STA ,B - 163
2045    54614 LDX ,B - 164
2046    27034 LDD ,X I * 34
2047   146116 COPY SD DT
2050   146154 COPY SA DL
2051    54615 LDX ,B - 163
2052    27030 LDD ,X I * 30
2053   146061 RADD ST DD
2054   147045 RADD ADC SL DA
2055    21204 STD I * - 174
```

`5 + (a4 + b4)`, `5 - (a4 + b4)`, `r1.c4 + (a4 + 1)`, `(a4 + 1) + la(i)` (LR):

```
565     25152 LDD I * 152
566    146116 COPY SD DT
567    146154 COPY SA DL
570     25152 LDD I * 152
571    146061 RADD ST DD
572    147045 RADD ADC SL DA
573     50154 LDT * 154
574    146061 RADD ST DD
575    147005 RADD ADC DA
576     21152 STD I * 152
640     25077 LDD I * 77
641    146116 COPY SD DT
642    146154 COPY SA DL
643     25077 LDD I * 77
644    146061 RADD ST DD
645    147045 RADD ADC SL DA
646    146716 COPY CM2 SD DT
647    147354 COPY ADC CM1 SA DL
650     24107 LDD * 107
651    146061 RADD ST DD
652    147045 RADD ADC SL DA
653     21075 STD I * 75
667     25050 LDD I * 50
670    146401 RINC DD
671    147005 RADD ADC DA
672    146116 COPY SD DT
673    146154 COPY SA DL
674     54051 LDX * 51
675     26001 LDD ,X 1
676    146061 RADD ST DD
677    147045 RADD ADC SL DA
700     21050 STD I * 50
777     25340 LDD I * - 40
1000   146401 RINC DD
1001   147005 RADD ADC DA
1002    20607 STD ,B - 171
1003    45340 LDA I * - 40
1004   154401 SHA 1
1005     4606 STA ,B - 172
1006    24607 LDD ,B - 171
1007   146116 COPY SD DT
1010   146154 COPY SA DL
1011    54606 LDX ,B - 172
1012    27332 LDD ,X I * - 46
1013   146061 RADD ST DD
1014   147045 RADD ADC SL DA
1015    21333 STD I * - 45
```

Stores: the value is described first, then the place. `h4 =: la(i)` has the index first
because nothing is written for the value; `la(i + 1) + 1 =: la(i)` has the value first,
and it waits (LK); the value of a store into a plain data-element is that data-element,
loaded again when it is needed: `a4 =: b4 =: la(i)` (LR).

```
1221    45232 LDA I * - 146
1222   172401 AAA 1
1223   154401 SHA 1
1224     4612 STA ,B - 166
1225    25222 LDD I * - 156
1226    54612 LDX ,B - 166
1227    23056 STD ,X I * 56
1230    45223 LDA I * - 155
1231   172401 AAA 1
1232   154401 SHA 1
1233   146157 COPY SA DX
1234    27051 LDD ,X I * 51
1235   146401 RINC DD
1236   147005 RADD ADC DA
1237    20610 STD ,B - 170
1240    45213 LDA I * - 165
1241   154401 SHA 1
1242     4612 STA ,B - 166
1243    24610 LDD ,B - 170
1244    54612 LDX ,B - 166
1245    23040 STD ,X I * 40
1560    25053 LDD I * 53
1561    21244 STD I * - 134
1562    45053 LDA I * 53
1563   154401 SHA 1
1564     4606 STA ,B - 172
1565    25240 LDD I * - 140
1566    54606 LDX ,B - 172
1567    23047 STD ,X I * 47
```

Calls. An operator that is a library call inside an argument that is not the first one
moves FREES like any call there: `add4(a4, a4 * b4)` (LR).

```
1270    25314 LDD I * - 64
1271    54602 LDX ,B - 176
1272    22006 STD ,X 6
1273   146175 COPY SX DA
1274   172410 AAA 10
1275     4602 STA ,B - 176
1276    25127 LDD I * 127
1277    54602 LDX ,B - 176
1300    22006 STD ,X 6
1301    25303 LDD I * - 75
1302   135124 JPL I * 124
1303   135265 JPL I * - 113
1304    20607 STD ,B - 171
1305    44602 LDA ,B - 176
1306   172770 AAA - 10
1307     4602 STA ,B - 176
1310    24607 LDD ,B - 171
1311    54602 LDX ,B - 176
1312    22010 STD ,X 10
1313   135114 JPL I * 114
1314   135254 JPL I * - 124
1315    21271 STD I * - 107
```

## 9. What is remembered of the pair A,D

The pair is known to hold a 32-bit data-element after its `LDD` or `STD` - one
data-element, the last one - and a load of it is left out. Probe LN, statement by
statement:

| source | code | says |
|---|---|---|
| `100000 =: a4 ; a4 =: b4 ; a4 + 1 =: c4` | `LDD * ; STD I a4 ; STD I b4 ; LDD I a4 ; RINC DD` | after the second store the pair is b4, not a4 |
| `a4 + b4 =: c4 ; c4 + 1 =: d4` | `... STD I c4 ; RINC DD` | a store leaves the data-element known |
| `a4 =: c4 ; b4 + c4 =: e4` | `STD I c4 ; COPY SD DT ; COPY SA DL ; LDD I b4` | the operand in A,D goes into L,T from there |
| `a4 =: c4 ; b4 * c4 =: e4` | `STD I c4 ; LDX ,B -176 ; STD ,X 6 ; LDD I b4` | kept over `LDX ,B` |
| `a4 * a4` (LH) | `LDD I a4 ; LDX ,B -176 ; STD ,X 6 ; LDD I a4` | not kept over a store through X |
| `IF a4 > b4 THEN 6 =: c4 ELSE 7 =: c4 ENDIF ; c4 + 1 =: d4` | `... STD I c4 ; LDD I c4 ; RINC DD` | forgotten at a label, also when both ways leave it (A is joined there, the pair is not) |
| `a4 =: c4 ; c4 CONVERT INTEGER =: v ; c4 + 1 =: d4` | `STD I c4 ; COPY SD DA ; STA I v ; LDD I c4` | forgotten when A is changed |
| `0 =: a4 ; 0 =: b4` | `LDD * ; STD I ; LDD * ; STD I` | a constant is not remembered |

```
510         0 STZ *
511         0 STZ *
512     24170 LDD * 170
513     21171 STD I * 171
514     21171 STD I * 171
515     25167 LDD I * 167
516    146401 RINC DD
517    147005 RADD ADC DA
520     21166 STD I * 166
624     25060 LDD I * 60
625     21061 STD I * 61
626    146116 COPY SD DT
627    146154 COPY SA DL
630     25055 LDD I * 55
631    146061 RADD ST DD
632    147045 RADD ADC SL DA
633     21064 STD I * 64
1022    25263 LDD I * - 115
1023   146116 COPY SD DT
1024   146154 COPY SA DL
1025    25257 LDD I * - 121
1026   141054 SKP DL GRE SA
1027   124004 JMP * 4
1030   142045 SKP DA UEQ SL
1031   143416 SKP DT MLST SD
1032   124004 JMP * 4
1033    24102 LDD * 102
1034    21252 STD I * - 126
1035   124003 JMP * 3
1036    24101 LDD * 101
1037    21247 STD I * - 131
1040    25246 LDD I * - 132
1041   146401 RINC DD
1042   147005 RADD ADC DA
1043    21252 STD I * - 126
1156    25365 LDD I * - 13
1157    21365 STD I * - 13
1160    54602 LDX ,B - 176
1161    22006 STD ,X 6
1162    25363 LDD I * - 15
1163   135363 JPL I * - 15
1164   135345 JPL I * - 33
1165    21362 STD I * - 16
```

Behind the skips and jumps of a relation the pair is what it was in front of them: `DO
WHILE b4 < c4 ; b4 + 1 =: b4` goes on with `RINC DD`, and `b4 - 1 =: b4 ; WHILE b4 > 3`
compares without a load (LG).

```
1550       24 LNF 56
1550   141045 SKP DA GRE SL
1551   124004 JMP * 4
1552   142045 SKP DA UEQ SL
1553   143461 SKP DD MLST ST
1554   124005 JMP * 5
1555   146401 RINC DD
1556   147005 RADD ADC DA
1557    21360 STD I * - 20
1560   124351 JMP * - 27
1574   171377 SAT - 1
1575   146304 COPY CM1 DL
1576    25341 LDD I * - 37
1577   146061 RADD ST DD
1600   147045 RADD ADC SL DA
1601    21336 STD I * - 42
1602   171003 SAT 3
1603   146104 COPY DL
1604   141054 SKP DL GRE SA
1605   124004 JMP * 4
1606   142045 SKP DA UEQ SL
1607   143416 SKP DT MLST SD
1610   124002 JMP * 2
1611   124363 JMP * - 15
```

X is kept over all the instructions on the pairs: `add4(a4 + 1, b4 - 1)` has one `LDX
,B -176` (LK).

```
710     25137 LDD I * 137
711    146401 RINC DD
712    147005 RADD ADC DA
713     54602 LDX ,B - 176
714     22006 STD ,X 6
715    171377 SAT - 1
716    146304 COPY CM1 DL
717     25133 LDD I * 133
720    146061 RADD ST DD
721    147045 RADD ADC SL DA
722     22010 STD ,X 10
723    135133 JPL I * 133
724    135133 JPL I * 133
```

## 10. Constants

| where | code | probe |
|---|---|---|
| a value of its own, an argument, the left of `-`, `*`, `/` | `LDD *` a pair from the list, also for 0, 5 and -1 | LA, LF, LK |
| the right of `+` | `LDT *` the LOW word of the pair `; RADD ST DD ; RADD ADC DA`, and `ADD *` the HIGH word of the same pair when that is not 0; `+ 1` is `RINC DD ; RADD ADC DA` | LF, LQ |
| the right of `-`, from -127 to 127 | `SAT -c ; COPY DL` or `COPY CM1 DL` by the sign of -c | LF, LQ |
| the right of `-`, anything else | `LDD * ; COPY CM2 SD DT ; COPY ADC CM1 SA DL` | LF |
| the right of a relation or the left of `+` (in front of a plain data-element), from -127 to 127 | `SAT c ; COPY DL` / `COPY CM1 DL` | LB, LF, LR |
| the same, anything else (128 and -128 too) | `LDD * ; COPY SD DT ; COPY SA DL` | LF, LR |
| 0 on the right of a relation | nothing: the skips have no second register | LB, LG |

`a4 + 5` and `a4 + 65536` with their pairs (LF): the two instructions of the second one
reach the two words of ONE pair.

```
514     25166 LDD I * 166
515     50172 LDT * 172
516    146061 RADD ST DD
517    147005 RADD ADC DA
654     25026 LDD I * 26
655     50057 LDT * 57
656    146061 RADD ST DD
657    147005 RADD ADC DA
660     60053 ADD * 53
661     21027 STD I * 27
706        24 LNF 2
706         0 STZ *
707         5 STZ * 5
733        24 LNF 2
733         1 STZ * 1
734         0 STZ *
```

`a4 - 5`, `a4 - 128`, `5 + a4`, `70000 + a4`, `5 - a4` (LF):

```
736        24 LNF 176
736    146304 COPY CM1 DL
737     25343 LDD I * - 35
740    146061 RADD ST DD
741    147045 RADD ADC SL DA
742     21346 STD I * - 32
756     24172 LDD * 172
757    146716 COPY CM2 SD DT
760    147354 COPY ADC CM1 SA DL
761     25321 LDD I * - 57
762    146061 RADD ST DD
763    147045 RADD ADC SL DA
764     21324 STD I * - 54
1066   171005 SAT 5
1067   146104 COPY DL
1070    25212 LDD I * - 166
1071   146061 RADD ST DD
1072   147045 RADD ADC SL DA
1073    21215 STD I * - 163
1107    24056 LDD * 56
1110   146116 COPY SD DT
1111   146154 COPY SA DL
1112    25055 LDD I * 55
1113   146061 RADD ST DD
1114   147045 RADD ADC SL DA
1115    21053 STD I * 53
1131    25036 LDD I * 36
1132   146716 COPY CM2 SD DT
1133   147354 COPY ADC CM1 SA DL
1134       24 LNF 11
1134    24036 LDD * 36
1135   146061 RADD ST DD
1136   147045 RADD ADC SL DA
1137    21031 STD I * 31
```

## 11. Values that are never negative

A 32-bit RANGE from 0 up (`INTEGER RANGE (0:100000)`) is compared without sign in the
HIGH words too: `MGRE` in the first skip. One such operand is enough; a 16-bit value
that is never negative and was widened does not do it (LJ: `u > a4` is `SKP DL GRE SA`).
With 0 on the right `>` and `>=` have `SKP MGRE SA`, `<` and `<=` keep the jump on the
sign of A. `r4 > q4`, `r4 < 5` (LT); `r4 > 0`, `r4 < 0` (LU):

```
1044   146116 COPY SD DT
1045   146154 COPY SA DL
1046    25235 LDD I * - 143
1047   141454 SKP DL MGRE SA
1050   124004 JMP * 4
1051   142045 SKP DA UEQ SL
1052   143416 SKP DT MLST SD
1053   124004 JMP * 4
1167   171005 SAT 5
1170   146104 COPY DL
1171    25351 LDD I * - 27
1172   141445 SKP DA MGRE SL
1173   124004 JMP * 4
1174   142045 SKP DA UEQ SL
1175   143461 SKP DD MLST ST
1176   124004 JMP * 4
1306    25036 LDD I * 36
1307   141450 SKP MGRE SA
1310   124004 JMP * 4
1311   142005 SKP DA UEQ
1312   143410 SKP MLST SD
1313   124004 JMP * 4
1345        2 LR 0
1346        2 LR 0
1347        2 LR 0
1350        2 LR 0
1351       24 LNF 176
1351   130404 JAN * 4
1352   142005 SKP DA UEQ
```

The 16-bit division and MOD found on the way (`emit100.c`, `binary`): the DIVIDEND alone
decides how it is made 32 bits for `RDIV` - one that is never negative with zeros (`SWAP
CLD SA DD`), any other with its sign (`SAD SHR 20`) - whatever the divisor is; MOD is the
same and `COPY SD DA`. A divisor of a type that reaches above 32767 makes it a 32-bit
division, a call of `5IDV` / `5IMOD`. `w / u`, `u MOD w`, `u MOD 7`, `w / b` (LU):

```
533     45161 LDA I * 161
534    154760 SAD SHR 20
535     20606 STD ,B - 172
536     45154 LDA I * 154
537    144151 SWAP CLD SA DD
540     54602 LDX ,B - 176
541     22006 STD ,X 6
542     24606 LDD ,B - 172
543    135160 JPL I * 160
544    135160 JPL I * 160
545    146115 COPY SD DA
546      5157 STA I * 157
547    170401 SAA 1
563     45127 LDA I * 127
564    144151 SWAP CLD SA DD
565     51127 LDT I * 127
566    141660 RDIV ST
567    146115 COPY SD DA
570      5135 STA I * 135
665     45025 LDA I * 25
666    144151 SWAP CLD SA DD
667    171007 SAT 7
670    141660 RDIV ST
671    146115 COPY SD DA
672      5033 STA I * 33
1030    45264 LDA I * - 114
1031   154760 SAD SHR 20
1032    51267 LDT I * - 111
1033   141660 RDIV ST
1034     5271 STA I * - 107
```

## 12. The lists of address words

Three things about where PLANC-100 F writes its lists came out of the 32-bit probes;
they are built in `emit100_regs.inc` (P4, P5).

**A constant pair takes two words of the list.** The list is not simply written 124
words past its oldest word: each thing on it has the place it will get, and the list is
measured from the smallest of "where it was put on the list, less the words in front of
it, less its own words beyond the first". With single words that is the oldest one.
With a pair as the oldest the list comes 123 words past it (QP1), with a single word
and a pair one word later 123 past the single word (QP3), with single constants in the
same places 124 (QP2, QP4):

```
711     24174 LDD * 174
712     21175 STD I * 175
1103   170401 SAA 1
1104   124005 JMP * 5
1105        1 STZ * 1
711      1174 STZ I * 174
712     24174 LDD * 174
713     21175 STD I * 175
1103     5006 STA I * 6
1104   124006 JMP * 6
1105        2 LR 461
711     44175 LDA * 175
712      5175 STA I * 175
1104     5004 STA I * 4
1105   124004 JMP * 4
1106      454 STZ ,B 54
```

**In front of the first skip of a relation between 32-bit values the limit is 119**,
five less than 124, whatever the relation (three to five words). The first skip at 118:
no list; at 119: the list stands in front of it (QA118, QA119; the same for `=`, `><`,
`>=` and the forms with 0: QB, QC, QG, QD, QE, QF):

```
662     25013 LDD I * 13
663    141045 SKP DA GRE SL
664    124004 JMP * 4
665    142045 SKP DA UEQ SL
666    143461 SKP DD MLST ST
667    124010 JMP * 10
670    170402 SAA 2
671    124005 JMP * 5
672        20 REF 5INIT
663     25006 LDD I * 6
664    124006 JMP * 6
665        20 REF 5INIT
666         2 LR 462
667         2 LR 463
670         2 LR 460
671         2 LR 456
672        24 LNF 24
672    141045 SKP DA GRE SL
673    124004 JMP * 4
```

With 0 on the right the first word is a jump on A from the start (JAN, JAF) and counts
as ONE word; the jump inside a relation, to the instruction behind its last jump, keeps
no word of a list.

**A jump whose label stands at the very place a list is written gets no word in that
list.** In LD the jump over the ELSE part at 667 goes to 715, straight behind the list
that starts at 672; the calls at 567 and 570 reach the words of the LAST list (766,
767), exactly 127 words on - which they can only if no word was counted for that jump:

```
567    135177 JPL I * 177
570    135177 JPL I * 177
667    124026 JMP * 26
670    170402 SAA 2
671      5022 STA I * 22
672    124023 JMP * 23
673        20 REF 5INIT
764    135006 JPL I * 6
765         2 LR 0
766        20 REF 5UTI4
767        20 REF 5ERET
```

## 13. `a4 / 0` is 3: what the library does

`100000 / 0` prints 3, `-100000 / 0` prints -3, `100000 MOD 0` prints 100000 (probe LH;
the divisor a data-element holding 0, and the constant 0). That is the real library
routine `5IDV`, not the emulator: its code, read from a real program file (LH.PROG,
3207B to 3373B; `5IMOD` at 3104B is PLANC code itself, `a - (a / b) * b`), is

1. **A divisor that fits 16 bits and is not 0**: the machine's own division, `RDIV ST`
   (3230-3237); if the quotient does not fit 16 bits the division is done again in
   three steps (3240-3302).
2. **Any other divisor, 0 among them** (3303-3371): the sign of the result is the sign
   of dividend-high XOR divisor-high; both are made positive; the dividend is shifted
   right, counting, until its high word is no longer above the divisor's high word
   (3331-3336); then, one round more than the number of shifts, the divisor is
   subtracted, a 1 goes into the quotient when the result is not negative, and the
   remainder is shifted left (3342-3361).

There is NO test for a divisor of 0. Subtracting 0 never goes negative, so every round
puts a 1 into the quotient: the result is 2^(n+1) - 1 where n is the number of shifts
that bring the dividend's high word down to 0 - 1 for a dividend below 65536, 3 for
100000 (high word 1), 7 for 200000 (high word 3) - with the sign of the dividend. No
error exit is taken and no handler runs. The manual does not promise more: OVERFLOW is
raised by "hardware checks only" (RM 7564-7565), and this path does no hardware
division. So ours calls the same routine with the same registers and gets the same 3;
nothing is worked out in another way. Run: 3 and -3 (LH); the values for other
dividends are read from the code, not measured.
