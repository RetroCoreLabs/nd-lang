# 32-bit values on the ND-100: what PLANC-100 F writes - measured, NOT built

Measured 2026-10-12 on the probes LA, LB, LC, LD and LE of `tests/oracle100` (their real
objects are in `tests/nd100-golden`; none is on a list of the gate, because the ND-100
back end refuses 32-bit values: `BUGS.md` nd100 D20). Every listing line is copied by a
script from a `NAME.CODE` file, the real BRF-LINKER's `LIST-BRF-CODE` of the object the
real PLANC-100 F wrote. Addresses and words are octal; listing addresses are one higher
than load addresses. This file is for whoever builds `src/be-nd100/emit100_long.inc`:
nothing here was taken from the ND-500 back end, and nothing here is built.

An INTEGER4 is two words, the high word first. It is worked on in the register pair A,D
(A the high word, D the low word); the second operand of an operator goes into the pair
L,T (L high, T low).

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

`a4 / 0` printed 3 under nd100x; what the library does there was not looked at.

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

## 7. What is not measured

The register memory for the pair A,D (LD 633-636 shows one case: `70000 =: a4 ; a4
CONVERT INTEGER =: v` is `LDD * ; STD I a4 ; COPY SD DA ; STA I v` - no load of a4);
INTEGER4 as a FOR variable; INTEGER4 in records; shifts; a wide RANGE that is not
INTEGER4; OUTPUT of an INTEGER4 with a format other than `I`.
