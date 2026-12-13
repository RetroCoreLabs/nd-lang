# ON ROUTINEERROR, MONITOR_CALL and what the chat sources needed behind them: the ND-100 patterns

Measured on the real PLANC-100 F with the probes of `tests/oracle100` named below, written
by `tools/oracle/probes100/genp10.py`, `genp11.py` and `genp12.py`; the listing lines are
copied out of the linker's `LIST-BRF-CODE` by `tools/oracle/gendoc100.py` from
`tools/oracle/doc-templates/handler-patterns.tpl` (run `tools/oracle/run-probes100.sh` on
the probes first; MC1 and MC2 with `ORACLE_LIBS=MON-CALL-1B-A00`). Built in
`src/planc/be-nd100/emit100_on.inc` (handlers, the word behind a call, the words of the stack
element), `emit100_mon.inc` (MONITOR_CALL), `emit100_bits.inc` (AND, OR, XOR),
`emit100_fill.inc` (a value into a whole BYTES), `emit100_part.inc` (a part of an array as
an argument) and `emit_data` of `emit100.c` (data-elements between the routines). What is
measured and not built says so, with its `BUGS.md` entry.

## 1. ON ROUTINEERROR DO ... ENDON

### 1.1 One handler (HN1)

```
ROUTINE VOID, INTEGER (INTEGER) : guard(p)
  INTEGER : loc
  0 =: loc
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
    ERRCODE =: h
  ENDON
  mayfail(p) =: loc
  mayfail(p + 4) =: loc
  loc RETURN
ENDROUTINE
```

```
477         6 AFR 2,463
477        24 LNF 34
477    146547 COPY AD1 SL DX
500    135033 JPL I * 33
501         0 STZ *
502       610 STZ ,B - 170
503    124012 JMP * 12
504    146147 COPY SL DX
505     14611 STX ,B - 167
506      4605 STA ,B - 173
507     45025 LDA I * 25
510    172401 AAA 1
511      5023 STA I * 23
512     44605 LDA ,B - 173
513      5022 STA I * 22
514    125611 JMP I ,B - 167
515     44606 LDA ,B - 172
516     54602 LDX ,B - 176
517      6006 STA ,X 6
520    135016 JPL I * 16
521    134363 JPL * - 15
522      4610 STA ,B - 170
523     44606 LDA ,B - 172
524    172404 AAA 4
525     54602 LDX ,B - 176
526      6006 STA ,X 6
527    135007 JPL I * 7
530    134354 JPL * - 24
531      4610 STA ,B - 170
532    135005 JPL I * 5
```

- **The handler is code in line, with a jump round it** (`JMP * 12` at 503).
- **It is entered with JPL**: the word behind a call, which is `JPL I (5ERET` without a
  handler (`routine-patterns.md` 3), is `JPL` straight to the handler (521, 530). A callee
  that leaves by its error exit runs that word.
- **The handler starts by saving its return address**: `COPY SL DX ; STX ,B - 167` - the L
  register, which the `JPL` set, into a word of the stack element that belongs to this
  handler. Then `STA ,B - 173`: the error value the callee left in A goes into ERRCODE,
  word 5 of the stack element.
- **`ERRCODE` in the handler** is that word: `LDA ,B - 173` (512). As the FIRST statement
  of a handler it needs no load: A still holds it (HN3 `errfirst`: `STA ,B - 173 ; STA I h`;
  HN4 `entrya`: `ERRCODE + 1` is `AAA 1`).

```
507         6 AFR 2,473
507        24 LNF 20
507    146547 COPY AD1 SL DX
510    135017 JPL I * 17
511         0 STZ *
512    124006 JMP * 6
513    146147 COPY SL DX
514     14606 STX ,B - 172
515      4605 STA ,B - 173
516      5012 STA I * 12
517    125606 JMP I ,B - 172
520    170407 SAA 7
521     54602 LDX ,B - 176
522      6006 STA ,X 6
523    135006 JPL I * 6
524    134367 JPL * - 11
525      5005 STA I * 5
526    135005 JPL I * 5
```

- **ENDON is `JMP I ,B - 167`**: back to the word behind the call that failed. The statement
  goes on there with whatever A holds: `mayfail(7) =: loc` stores what the handler left in
  A, so `guard(3)` gives 7 in the probe.
- An empty handler is its three entry lines and the `JMP I` (HN3 `empty`):

```
607         6 AFR 2,536
607        24 LNF 17
607    146547 COPY AD1 SL DX
610    135016 JPL I * 16
611         0 STZ *
612    124005 JMP * 5
613    146147 COPY SL DX
614     14606 STX ,B - 172
615      4605 STA ,B - 173
616    125606 JMP I ,B - 172
617    170411 SAA 11
620     54602 LDX ,B - 176
621      6006 STA ,X 6
622    135005 JPL I * 5
623    134370 JPL * - 10
624      5004 STA I * 4
625    135004 JPL I * 4
```

### 1.2 Which handler is in force where (HN2)

The text alone decides. Behind an ENDON its handler is in force to the end of the routine,
also behind the ENDIF of an IF the ON stands in; inside the body of a handler the one that
was in force in front of its ON: none in the first handler, the earlier one in a later
handler. That is PLANC-500 G's rule too (`src/planc/fe/lower.c`, `N_ON`).

`first`: a call inside the first handler is followed by `JPL I (5ERET` (514-515):

```
477         6 AFR 2,463
477        24 LNF 30
477    146547 COPY AD1 SL DX
500    135027 JPL I * 27
501         0 STZ *
502    124016 JMP * 16
503    146147 COPY SL DX
504     14607 STX ,B - 171
505      4605 STA ,B - 173
506     45022 LDA I * 22
507    172401 AAA 1
510      5020 STA I * 20
511     44606 LDA ,B - 172
512     54602 LDX ,B - 176
513      6006 STA ,X 6
514    135015 JPL I * 15
515    135015 JPL I * 15
516      5015 STA I * 15
517    125607 JMP I ,B - 171
520    170411 SAA 11
521     54602 LDX ,B - 176
522      6006 STA ,X 6
523    135006 JPL I * 6
524    134357 JPL * - 21
525      5007 STA I * 7
526    135007 JPL I * 7
```

`second`: the call inside the second handler is followed by `JPL` to the FIRST (563-564),
and each handler has a jump round it of its own (541 goes to 551, the second jump):

```
536         6 AFR 2,501
536        24 LNF 40
536    146547 COPY AD1 SL DX
537    135037 JPL I * 37
540         0 STZ *
541    124010 JMP * 10
542    146147 COPY SL DX
543     14607 STX ,B - 171
544      4605 STA ,B - 173
545     45032 LDA I * 32
546    172412 AAA 12
547      5030 STA I * 30
550    125607 JMP I ,B - 171
551    124016 JMP * 16
552    146147 COPY SL DX
553     14610 STX ,B - 170
554      4605 STA ,B - 173
555     45022 LDA I * 22
556    172544 AAA 144
557      5020 STA I * 20
560     44606 LDA ,B - 172
561     54602 LDX ,B - 176
562      6006 STA ,X 6
563    135015 JPL I * 15
564    134356 JPL * - 22
565      5014 STA I * 14
566    125610 JMP I ,B - 170
567    170411 SAA 11
570     54602 LDX ,B - 176
571      6006 STA ,X 6
572    135006 JPL I * 6
573    134357 JPL * - 21
574      5006 STA I * 6
575    135006 JPL I * 6
```

`inif`: a handler declared inside an IF is in force behind the ENDIF too (645: `JPL` to
the handler at 624):

```
604         6 AFR 3,540
604        24 LNF 44
604    146547 COPY AD1 SL DX
605    135043 JPL I * 43
606         0 STZ *
607    124010 JMP * 10
610    146147 COPY SL DX
611     14607 STX ,B - 171
612      4605 STA ,B - 173
613     45036 LDA I * 36
614     60036 ADD * 36
615      5034 STA I * 34
616    125607 JMP I ,B - 171
617     44606 LDA ,B - 172
620    171001 SAT 1
621    140065 SKP DA EQL ST
622    124017 JMP * 17
623    124010 JMP * 10
624    146147 COPY SL DX
625     14610 STX ,B - 170
626      4605 STA ,B - 173
627     45022 LDA I * 22
630    172405 AAA 5
631      5020 STA I * 20
632    125610 JMP I ,B - 170
633    170411 SAA 11
634     54602 LDX ,B - 176
635      6006 STA ,X 6
636    135015 JPL I * 15
637    134365 JPL * - 13
640      5014 STA I * 14
641    170411 SAA 11
642     54602 LDX ,B - 176
643      6006 STA ,X 6
644    135007 JPL I * 7
645    134357 JPL * - 21
646      5006 STA I * 6
647    135006 JPL I * 6
```

### 1.3 The word behind a library call (HN3, HN7)

With a handler in force the word behind the call of 5UTI4, 5UTBY, 5UTBO, 5IMU, 5IDV, 5IMOD
and 5MON_P is `JPL` to the handler - but behind **5MOVE** it stays `JPL I (5ERET` (710-711:
the two words at 760 and 761 are 5MOVE and 5ERET). An OUTPUT inside the first handler has
`JPL I (5ERET` (HN3 `inside`, 561-562).

```
645    170401 SAA 1
646     54602 LDX ,B - 176
647      6006 STA ,X 6
650    170401 SAA 1
651    144151 SWAP CLD SA DD
652     50074 LDT * 74
653     32007 STF ,X 7
654     45073 LDA I * 73
655    154760 SAD SHR 20
656     22012 STD ,X 12
657    135071 JPL I * 71
660    134356 JPL * - 22
661    170401 SAA 1
662     54602 LDX ,B - 176
663      6006 STA ,X 6
664    170401 SAA 1
665    144151 SWAP CLD SA DD
666     50063 LDT * 63
667     32007 STF ,X 7
670    170402 SAA 2
671    144151 SWAP CLD SA DD
672     50060 LDT * 60
673     32012 STF ,X 12
674    135057 JPL I * 57
675    134341 JPL * - 37
676    170405 SAA 5
677    144151 SWAP CLD SA DD
700     50054 LDT * 54
701     54602 LDX ,B - 176
702     32006 STF ,X 6
703    170405 SAA 5
704    144151 SWAP CLD SA DD
705     50050 LDT * 50
706     32011 STF ,X 11
707     24047 LDD * 47
710    135050 JPL I * 50
711    135050 JPL I * 50
712     25050 LDD I * 50
713     54602 LDX ,B - 176
714     22006 STD ,X 6
715     25046 LDD I * 46
716    135046 JPL I * 46
717    134317 JPL * - 61
720     21043 STD I * 43
721     25041 LDD I * 41
722     54602 LDX ,B - 176
723     22006 STD ,X 6
724     25037 LDD I * 37
725    135040 JPL I * 40
726    134310 JPL * - 70
727     21033 STD I * 33
730    170401 SAA 1
731     54602 LDX ,B - 176
732      6006 STA ,X 6
733    170401 SAA 1
734    144151 SWAP CLD SA DD
735     50031 LDT * 31
736     32007 STF ,X 7
737     25024 LDD I * 24
740     22012 STD ,X 12
741    135007 JPL I * 7
742    134274 JPL * - 104
743    135024 JPL I * 24
```

### 1.4 What is remembered (HN4)

Nothing is known behind the jump round a handler - not A (`p =: g ; ON ... ENDON ; g + 1`
loads g again, 525), not X (`keepx`), not the data-element last set to 0 (`keepz`), not T:

```
510         6 AFR 1,502
510        24 LNF 21
510    146547 COPY AD1 SL DX
511    135020 JPL I * 20
512         0 STZ *
513     44606 LDA ,B - 172
514      5016 STA I * 16
515    124010 JMP * 10
516    146147 COPY SL DX
517     14607 STX ,B - 171
520      4605 STA ,B - 173
521     45012 LDA I * 12
522    172401 AAA 1
523      5010 STA I * 10
524    125607 JMP I ,B - 171
525     45005 LDA I * 5
526    172401 AAA 1
527      5005 STA I * 5
530    135005 JPL I * 5
```

At the entry A is known to hold ERRCODE and nothing else; behind a call a handler is in
force for, the store of the out-value leaves A known as after any call (`behind`, 754-755:
`STA I g ; AAA 1`).

### 1.5 The words of the stack element (HN4, HN7, HN8)

PLANC-100 F has one list of words behind the parameters, the value word and the locals. A
value that waits takes the first free word of its size and gives it back; the word of a
handler, the limit of a FOR that is worked out and the value of a store into a whole
BYTES take the first free SINGLE word at their statement and keep it. `waits` (the local
at -172; two waiting values at -171, -170; the first handler at -171; the values then at
-170, -167; the second handler at -170):

```
1000        6 AFR 2,736
1000       24 LNF 65
1000   146547 COPY AD1 SL DX
1001   135064 JPL I * 64
1002        0 STZ *
1003    45063 LDA I * 63
1004   172401 AAA 1
1005     4607 STA ,B - 171
1006    45061 LDA I * 61
1007   172776 AAA - 2
1010     4610 STA ,B - 170
1011    44607 LDA ,B - 171
1012    64610 SUB ,B - 170
1013     4606 STA ,B - 172
1014   124010 JMP * 10
1015   146147 COPY SL DX
1016    14607 STX ,B - 171
1017     4605 STA ,B - 173
1020    45050 LDA I * 50
1021   172401 AAA 1
1022     5046 STA I * 46
1023   125607 JMP I ,B - 171
1024    45042 LDA I * 42
1025   172403 AAA 3
1026     4610 STA ,B - 170
1027    45040 LDA I * 40
1030   172774 AAA - 4
1031     4611 STA ,B - 167
1032    44610 LDA ,B - 170
1033    64611 SUB ,B - 167
1034     5035 STA I * 35
1035    44606 LDA ,B - 172
1036    54602 LDX ,B - 176
1037     6006 STA ,X 6
1040   135032 JPL I * 32
1041   134354 JPL * - 24
1042     5024 STA I * 24
1043   124010 JMP * 10
1044   146147 COPY SL DX
1045    14610 STX ,B - 170
1046     4605 STA ,B - 173
1047    45021 LDA I * 21
1050   172402 AAA 2
1051     5017 STA I * 17
1052   125610 JMP I ,B - 170
1053    45013 LDA I * 13
1054   172405 AAA 5
1055     4611 STA ,B - 167
1056    45011 LDA I * 11
1057   172772 AAA - 6
```

`forlim` of HN7 (i at -171; the first limit at -170 stays taken behind its loop; the
handler at -167; the next limit at -166):

```
712         6 AFR 4,572
712        24 LNF 71
712    146547 COPY AD1 SL DX
713    135070 JPL I * 70
714         0 STZ *
715    170401 SAA 1
716      4607 STA ,B - 171
717     44606 LDA ,B - 172
720    172401 AAA 1
721      4610 STA ,B - 170
722    146156 COPY SA DT
723     44607 LDA ,B - 171
724    141056 SKP DT GRE SA
725    124012 JMP * 12
726     45056 LDA I * 56
727    172401 AAA 1
730      5054 STA I * 54
731     54607 LDX ,B - 171
732    146575 COPY AD1 SX DA
733      4607 STA ,B - 171
734     50610 LDT ,B - 170
735    140067 SKP DX EQL ST
736    124370 JMP * - 10
737    124010 JMP * 10
740    146147 COPY SL DX
741     14611 STX ,B - 167
742      4605 STA ,B - 173
743     45041 LDA I * 41
744    172401 AAA 1
745      5037 STA I * 37
746    125611 JMP I ,B - 167
747    170401 SAA 1
750      4607 STA ,B - 171
751     44606 LDA ,B - 172
752    172402 AAA 2
753      4612 STA ,B - 166
754    146156 COPY SA DT
755     44607 LDA ,B - 171
756    141056 SKP DT GRE SA
757    124012 JMP * 12
760     45024 LDA I * 24
```

`hist` of HN8: an index waits in -165; the first handler takes -165; the three words of an
array part are -164 to -162; the second handler takes -161, not a word of the free three;
the count word is 10:

```
511         6 AFR 5,475
511        24 LNF 113
511    146547 COPY AD1 SL DX
512    135112 JPL I * 112
513         0 STZ *
514    170401 SAA 1
515      4611 STA ,B - 167
516     54611 LDX ,B - 167
517    173777 AAX - 1
520     45105 LDA I * 105
521     60611 ADD ,B - 167
522    172777 AAA - 1
523      4613 STA ,B - 165
524     50102 LDT * 102
525    142200 LBYT
526     54613 LDX ,B - 165
527     50100 LDT * 100
530    142600 SBYT
531     54611 LDX ,B - 167
532    146575 COPY AD1 SX DA
533      4611 STA ,B - 167
534    171005 SAT 5
535    140067 SKP DX EQL ST
536    124360 JMP * - 20
537    170460 SAA 60
540     60606 ADD ,B - 172
541     55064 LDX I * 64
542    173405 AAX 5
543     50064 LDT * 64
544    142600 SBYT
545       610 STZ ,B - 170
546    124007 JMP * 7
547    146147 COPY SL DX
550     14613 STX ,B - 165
551      4605 STA ,B - 173
552    170401 SAA 1
553      4612 STA ,B - 166
554    125613 JMP I ,B - 165
555       612 STZ ,B - 166
556     45047 LDA I * 47
557    172405 AAA 5
560    144151 SWAP CLD SA DD
561     50046 LDT * 46
562     30614 STF ,B - 164
563     34614 LDF ,B - 164
564     54602 LDX ,B - 176
565     32006 STF ,X 6
566     44606 LDA ,B - 172
567      6011 STA ,X 11
570    135040 JPL I * 40
571    134356 JPL * - 22
572      4610 STA ,B - 170
573     44612 LDA ,B - 166
574    131026 JAZ * 26
575    124007 JMP * 7
576    146147 COPY SL DX
577     14617 STX ,B - 161
600      4605 STA ,B - 173
601    170401 SAA 1
602      4612 STA ,B - 166
603    125617 JMP I ,B - 161
604       612 STZ ,B - 166
605     45020 LDA I * 20
606    172405 AAA 5
607    144151 SWAP CLD SA DD
610     50017 LDT * 17
611     30614 STF ,B - 164
612     34614 LDF ,B - 164
613     54602 LDX ,B - 176
614     32006 STF ,X 6
615    170424 SAA 24
616      6011 STA ,X 11
617    135011 JPL I * 11
620    134356 JPL * - 22
621      4610 STA ,B - 170
622     44610 LDA ,B - 170
623    135006 JPL I * 6
```

### 1.6 A handler far in front of its call (HN5)

At most 128 words back the word is `JPL *` (667); further back it goes through a word with
the handler's address, `JPL I *` (767 and the word at 773):

```
663    170411 SAA 11
664     54602 LDX ,B - 176
665      6006 STA ,X 6
666    135104 JPL I * 104
667    134214 JPL * - 164
670      5007 STA I * 7
765         2 LR 461
766        24 LNF 4
766    135377 JPL I * - 1
767    135004 JPL I * 4
770      5307 STA I * - 71
771    135003 JPL I * 3
772         2 LR 461
773         2 LR 503
```

### 1.7 Measured, not built

**A value that waits inside a handler** (`BUGS.md` nd100 D32). The body of a handler takes
the same words for waiting values as the statements round it: `share` of HN7 keeps `g + 3`
in -170 inside the handler and `g + 1` in -170 while the call that fails runs, so the
handler writes over the waiting value and the probe prints 16 where 11 - (-3) is 14. Ours
refuses such a handler.

```
524         6 AFR 3,516
524        24 LNF 36
524    146547 COPY AD1 SL DX
525    135035 JPL I * 35
526         0 STZ *
527    124016 JMP * 16
530    146147 COPY SL DX
531     14607 STX ,B - 171
532      4605 STA ,B - 173
533     45030 LDA I * 30
534    172403 AAA 3
535      4610 STA ,B - 170
536     45026 LDA I * 26
537    172774 AAA - 4
540      4611 STA ,B - 167
541     44610 LDA ,B - 170
542     64611 SUB ,B - 167
543      5022 STA I * 22
544    125607 JMP I ,B - 171
545     45016 LDA I * 16
546    172401 AAA 1
547      4610 STA ,B - 170
550     44606 LDA ,B - 172
551     54602 LDX ,B - 176
552      6006 STA ,X 6
553    135013 JPL I * 13
554    134354 JPL * - 24
555      4611 STA ,B - 167
556     44610 LDA ,B - 170
557     64611 SUB ,B - 167
560      5004 STA I * 4
561    135006 JPL I * 6
```

**RETURN and ERRETURN inside a handler** (HN6; BUILT in round thirteen for the ND-100: probes
HR1 to HR3 are the real object, `55 RETURN` is `SAA 67 ; JPL I (5LEAV`, `ERRCODE + 100
ERRETURN` is `AAA 144 ; JPL I (5ERET` because A still holds ERRCODE, and a RETURN with no
value is `JPL I (5LEAV`). They are the ordinary calls of 5LEAV and 5ERET, and the `JMP I` of
the ENDON is still written behind:

```
477         6 AFR 2,463
477        24 LNF 21
477    146547 COPY AD1 SL DX
500    135020 JPL I * 20
501         0 STZ *
502    124007 JMP * 7
503    146147 COPY SL DX
504     14610 STX ,B - 170
505      4605 STA ,B - 173
506    170467 SAA 67
507    135012 JPL I * 12
510    125610 JMP I ,B - 170
511     44606 LDA ,B - 172
512     54602 LDX ,B - 176
513      6006 STA ,X 6
514    135006 JPL I * 6
515    134366 JPL * - 12
516      5005 STA I * 5
517    135002 JPL I * 2
524         6 AFR 3,501
524        24 LNF 21
524    146547 COPY AD1 SL DX
525    135020 JPL I * 20
526         0 STZ *
527    124007 JMP * 7
530    146147 COPY SL DX
531     14610 STX ,B - 170
532      4605 STA ,B - 173
533    172544 AAA 144
534    135012 JPL I * 12
535    125610 JMP I ,B - 170
536     44606 LDA ,B - 172
537     54602 LDX ,B - 176
540      6006 STA ,X 6
541    135006 JPL I * 6
542    134366 JPL * - 12
543      5005 STA I * 5
544    135005 JPL I * 5
```

**ON OVERFLOW** (`BUGS.md` nd100 D31; built, see section 1.8 below). The
handler has the same entry; behind an arithmetic instruction that can overflow stand `BSKP
ZRO SSQ` and `JPL` to the handler (567-570), and a call under it keeps `JPL I (5ERET`
(575-576). The probe prints 1001: the handler ran.

```
552         6 AFR 3,526
552        24 LNF 27
552    146547 COPY AD1 SL DX
553    135026 JPL I * 26
554         0 STZ *
555    124010 JMP * 10
556    146147 COPY SL DX
557     14607 STX ,B - 171
560      4605 STA ,B - 173
561     45021 LDA I * 21
562     60021 ADD * 21
563      5017 STA I * 17
564    125607 JMP I ,B - 171
565     44606 LDA ,B - 172
566    120016 MPY * 16
567    175040 BSKP ZRO SSQ
570    134366 JPL * - 12
571      5014 STA I * 14
572    170402 SAA 2
573     54602 LDX ,B - 176
574      6006 STA ,X 6
575    135011 JPL I * 11
576    135011 JPL I * 11
577      5011 STA I * 11
600    135011 JPL I * 11
```

### 1.8 ON ASSERTFALSE and ON OVERFLOW (both built)

**ASSERT** (probes AS1, AS2; the real object): the condition's jump over a call. With an
`ON ASSERTFALSE` handler in force the call is `JPL handler`, without one it is the library's
`JPL I (5FATA`; no word stands behind either. The handler's entry is the ROUTINEERROR one
(`COPY SL DX ; STX ,B t ; STA ,B -173`). A call that fails is NOT sent to an ASSERTFALSE
handler and an ASSERT is not sent to a ROUTINEERROR one: the front end says which kind of
handler a `IRS_SUB_ENTRY` is (`ir_stmt.handler`), the back end keeps two handlers in force
(`on_force`, `assert_force`).

```
AS1  ON ASSERTFALSE DO cnt + 1 =: cnt ENDON ; ASSERT p > 3 ; g + 1 =: g
474   44606 LDA ,B - 172
475  171003 SAT 3
476  141056 SKP DT GRE SA
477  124002 JMP * 2            over the call
500  134365 JPL * - 13         the handler
501   45006 LDA I * 6          the next statement loads g again
AS2  the same without a handler:  470 135006 JPL I * 6   -> REF 5FATA
```

**ON OVERFLOW** (probes OV0 to OVG, OVD; `tests/oracle100`). A handler has the entry of a
ROUTINEERROR one. The test `BSKP ZRO SSQ ; JPL handler` stands behind the instruction of an
operator of the source that can overflow, and nowhere else. Measured, with the handler
called (1000 in `cnt`) or not (0):

| operator | instruction | test behind it |
|---|---|---|
| `u + v`, `u + 1000`, `u + 1` | `ADD`, `AAA` | `BSKP ZRO SSQ ; JPL` |
| `u - v`, `v - u`, `u - 1` | `SUB`, `AAA -1` | `BSKP ZRO SSQ ; JPL` |
| `u * v`, `u * 3`, `u * u` | `MPY` | `BSKP ZRO SSQ ; JPL` |
| `u / v`, `u / 3` | `RDIV ST` | `BSKP ONE SSZ ; BSKP ZRO SSQ ; JPL` (`-32768 / -1` ran the handler; `30000 / 3` is tested too, it does not overflow) |
| `u MOD v` | `RDIV ST` | none |
| `- u`, `ABS(u)`, `u SHIFT 3`, `u ** 2` | none or a call | none |

A store into an array element (`u * v =: ia(2)`, OVD) has the test behind the `MPY` only.
**Built 2026-10-19** (`ovf_after` and `ovf_test` in `emit100_on.inc`; `ir_stmt.handler` is 2
for the handler; `measurements/on-overflow-nd100-2026-10-19.md`). Second round of probes, all
the real object word for word (OVH to OVQ):

| form | real code | probe |
|---|---|---|
| an array element as an operand (`u + ia(2)`, `ia(1) - u`, `u * ia(3)`) | `ADD ,B` / `SUB ,B` / `MPY ,B` behind `LDA ,X I`, then the test | OVI |
| `u + v =: g ; g + 1 =: h` | `STA I g ; AAA 1`: A is not loaded again, the test does not make the register memory forget | OVJ |
| INTEGER4 `+`, `-` | `RADD ST DD ; RADD ADC SL DA ; BSKP ZRO SSQ ; JPL`; `*` and `/` the library call, no test | OVK |
| `g * 2` | `SHA 1` and the test (`u SHIFT 3` has none) | OVL, OVN |
| the step of a FOR | `COPY AD1 SX DA`, no test; the body is tested | OVL |
| `(u + v) * (u - v)`, `u - v - 5` | one test behind each instruction | OVN |
| `IF u + v > 3`, `IF u * 2 > 100`, `u - 40000` | the test behind the operator, then the compare | OVO |
| handler out of reach of JPL (70 statements on) | `BSKP ZRO SSQ ; JPL I * 3`, the handler's address in the list | OVH |
| ROUTINEERROR handler first, OVERFLOW second | independent: calls go to the first, operators to the second | OVM |
| OVERFLOW first, ROUTINEERROR second | the body of the second is tested (`AAA 1` and `ADD` both) | OVQ |

Not measured, refused by name (`an operator of this form under ON OVERFLOW`): any operator
whose last instruction is not ADD, SUB, MPY, AAA, SHA (a product), `RDIV ST`, or `RADD ADC SL
DA` (INTEGER4) - `u + u` (RADD SA DA), `v + 1` from T (COPY AD1), a division by a power of
two, an INTEGER4 operator with a constant, an index that is worked out.

## 2. MONITOR_CALL (MC1, MC2)

Every operand is handed over as an ADDRESS, the call number first, to the routine `5MON_P`
of the Monitor Call Package (`MON-CALL-1B-A00:BRF`; the program is loaded with it in front
of the runtime). A constant or a value that is worked out goes into a word of the stack
element first, and `COPY SB DA ; AAA d` makes the address of that word; a data-element of
the module hands its address word over as it is (`LDA *`).

`65 =: ch ; MONITOR_CALL(2B, 1, ch)`:

```
503    170501 SAA 101
504      5076 STA I * 76
505    170402 SAA 2
506      4606 STA ,B - 172
507    146135 COPY SB DA
510    172606 AAA - 172
511     54602 LDX ,B - 176
512      6006 STA ,X 6
513    170401 SAA 1
514      4607 STA ,B - 171
515    146135 COPY SB DA
516    172607 AAA - 171
517      6007 STA ,X 7
520     44062 LDA * 62
521      6010 STA ,X 10
522    135061 JPL I * 61
523    135061 JPL I * 61
```

`MONITOR_CALL('OutByte', 1, ch + 1)` - the name gives the same number 2; the value `ch + 1`
is worked out into a third word:

```
524    170402 SAA 2
525      4606 STA ,B - 172
526    146135 COPY SB DA
527    172606 AAA - 172
530     54602 LDX ,B - 176
531      6006 STA ,X 6
532    170401 SAA 1
533      4607 STA ,B - 171
534    146135 COPY SB DA
535    172607 AAA - 171
536      6007 STA ,X 7
537     45043 LDA I * 43
540    172401 AAA 1
541      4610 STA ,B - 170
542    146135 COPY SB DA
543    172610 AAA - 170
544      6010 STA ,X 10
545    135036 JPL I * 36
546    135036 JPL I * 36
```

`MONITOR_CALL(11B, a, b)` with two data-elements:

```
550    170411 SAA 11
551      4606 STA ,B - 172
552    146135 COPY SB DA
553    172606 AAA - 172
554     54602 LDX ,B - 176
555      6006 STA ,X 6
556     44027 LDA * 27
557      6007 STA ,X 7
560     44026 LDA * 26
561      6010 STA ,X 10
562    135021 JPL I * 21
563    135021 JPL I * 21
```

Locals and a parameter are `COPY SB DA ; AAA d` - `MONITOR_CALL('ExecutionInfo', x, y, p,
a)` with x, y locals and p a parameter; the number 143B fits `SAA`:

```
554    170543 SAA 143
555      4613 STA ,B - 165
556    146135 COPY SB DA
557    172613 AAA - 165
560     54602 LDX ,B - 176
561      6006 STA ,X 6
562    146135 COPY SB DA
563    172607 AAA - 171
564      6007 STA ,X 7
565    146135 COPY SB DA
566    172610 AAA - 170
567      6010 STA ,X 10
570    146135 COPY SB DA
571    172606 AAA - 172
572      6011 STA ,X 11
573     44052 LDA * 52
574      6012 STA ,X 12
575    135046 JPL I * 46
576    135046 JPL I * 46
```

A 32-bit local is the address of its first word (`MONITOR_CALL(11B, l4, x)`):

```
577    170411 SAA 11
600      4613 STA ,B - 165
601    146135 COPY SB DA
602    172613 AAA - 165
603     54602 LDX ,B - 176
604      6006 STA ,X 6
605    146135 COPY SB DA
606    172611 AAA - 167
607      6007 STA ,X 7
610    146135 COPY SB DA
611    172607 AAA - 171
612      6010 STA ,X 10
613    135030 JPL I * 30
614    135030 JPL I * 30
```

An element of a word array with a constant index is the address for index 0 and `AAA`;
a constant operand that does not fit `SAA` comes through a word of the list
(`MONITOR_CALL(11B, ia(2), 300)`):

```
615    170411 SAA 11
616      4613 STA ,B - 165
617    146135 COPY SB DA
620    172613 AAA - 165
621     54602 LDX ,B - 176
622      6006 STA ,X 6
623     44023 LDA * 23
624    172402 AAA 2
625      6007 STA ,X 7
626     44021 LDA * 21
627      4614 STA ,B - 164
630    146135 COPY SB DA
631    172614 AAA - 164
632      6010 STA ,X 10
633    135010 JPL I * 10
634    135010 JPL I * 10
```

BYTES is the three words of its descriptor, like an argument of a call, and a 32-bit
data-element of the module its address word; the number 221B does not fit `SAA`; with a
handler in force the word behind the call is `JPL` to it
(`MONITOR_CALL(221B, nm, s4, n4)`):

```
664     44045 LDA * 45
665      4611 STA ,B - 167
666    146135 COPY SB DA
667    172611 AAA - 167
670     54602 LDX ,B - 176
671      6006 STA ,X 6
672    170477 SAA 77
673    144151 SWAP CLD SA DD
674     50036 LDT * 36
675     32007 STF ,X 7
676     44035 LDA * 35
677      6012 STA ,X 12
700     44034 LDA * 34
701      6013 STA ,X 13
702    135033 JPL I * 33
703    134352 JPL * - 26
```

`MONITOR_CALL('TimeOut', a, b, x)` under the same handler:

```
704     44032 LDA * 32
705      4611 STA ,B - 167
706    146135 COPY SB DA
707    172611 AAA - 167
710     54602 LDX ,B - 176
711      6006 STA ,X 6
712     44025 LDA * 25
713      6007 STA ,X 7
714     44024 LDA * 24
715      6010 STA ,X 10
716    146135 COPY SB DA
717    172607 AAA - 171
720      6011 STA ,X 11
721    135014 JPL I * 14
722    134333 JPL * - 45
```

The words taken for the number, constants and values are given back behind the call.
Not measured, refused (`BUGS.md` nd100 D28): a number that is no constant, a 32-bit
constant or value, a BYTES element, an element with another index, a record, an imported
data-element, a part of an array, a call inside an operand.

**The file with the names.** A name in place of a number is looked up in
the file `(SYSTEM)MON-CALL-NAMES-A:DATA`, which comes with the Monitor Call Package and is
on the oracle's pack. Ours reads `MON-CALL-NAMES.DATA` from a directory given with `-I`
(its copy is `tests/corpus/include/MON-CALL-NAMES.DATA`). Without the file both compilers
say the same at the line of the first NAME, and a call with a number compiles. Measured
2026-10-13 on PLANC-100 F with MC1 on a copy of the pack from which the file was taken
(`ndtool --rm SYSTEM/MON-CALL-NAMES-A:DATA`):

```
      9/MAIN  *** ERROR   - THE MON-CALL-NAMES FILE WAS NOT FOUND
     15 LINES COMPILED.       1 DIAGNOSTICS.
```

and `planc --target 100 tests/oracle100/MC1.PLNC` without `-I` says `MC1.PLNC:9: THE
MON-CALL-NAMES FILE WAS NOT FOUND`.

## 3. AND, OR, XOR between 16-bit values (WO1, WO2)

AND and OR are the machine's AND and ORA with the operand in memory; a constant is always
a word of the list, also 127, -1 and 0. In a routine (`p AND q`, `c AND m`, `c OR q`, `c XOR
p`, `c AND 127`):

```
465     44606 LDA ,B - 172
466     70607 AND ,B - 171
467      4611 STA ,B - 167
470     71013 AND I * 13
471      4611 STA ,B - 167
472     74607 ORA ,B - 171
473      4611 STA ,B - 167
474     50606 LDT ,B - 172
475    145065 REXO ST DA
476      4611 STA ,B - 167
477     70005 AND * 5
500      4611 STA ,B - 167
501    135004 JPL I * 4
```

`x AND 127`, `x AND m`, `x OR 7`:

```
531     45165 LDA I * 165
532     70167 AND * 167
533      5167 STA I * 167
567     45127 LDA I * 127
570     71130 AND I * 130
571      5131 STA I * 131
606     45110 LDA I * 110
607     74122 ORA * 122
610      5112 STA I * 112
```

XOR has no operand in memory: the right operand goes into T and `REXO ST DA` follows
(`x XOR 7`, `x XOR m`):

```
663     45033 LDA I * 33
664    171007 SAT 7
665    145065 REXO ST DA
666      5034 STA I * 34
750     45346 LDA I * - 32
751     51347 LDT I * - 31
752    145065 REXO ST DA
753      5347 STA I * - 31
```

A side that is worked out: `x AND (m + 1)` works the right side out first; two worked-out
sides keep the left one in a word (`(x + 1) OR (m - 1)`, `(x + 1) XOR (m - 1)`):

```
1010    45310 LDA I * - 70
1011   172401 AAA 1
1012    71304 AND I * - 74
1013     5307 STA I * - 71
1030    45266 LDA I * - 112
1031   172401 AAA 1
1032     4606 STA ,B - 172
1033    45265 LDA I * - 113
1034   172777 AAA - 1
1035    74606 ORA ,B - 172
1036     5264 STA I * - 114
1053    45243 LDA I * - 135
1054   172401 AAA 1
1055     4606 STA ,B - 172
1056    45242 LDA I * - 136
1057   172777 AAA - 1
1060    50606 LDT ,B - 172
1061   145065 REXO ST DA
1062     5240 STA I * - 140
```

With elements (`x AND ia(i)`, `ia(i) AND m`, `bs(i) AND 95`):

```
576     45107 LDA I * 107
577     55111 LDX I * 111
600     73111 AND ,X I * 111
601      5117 STA I * 117
616     55072 LDX I * 72
617     47072 LDA ,X I * 72
620     71067 AND I * 67
621      5077 STA I * 77
636     55052 LDX I * 52
637     50065 LDT * 65
640    142200 LBYT
641     70064 AND * 64
642      5056 STA I * 56
```

Measured, not built (`BUGS.md` nd100 D33): a BYTES element as the RIGHT operand - the left
operand is loaded, lost in the `LBYT` and taken from memory after it (`x OR bs(i)`):

```
507     45050 LDA I * 50
510     55050 LDX I * 50
511     50050 LDT * 50
512    142200 LBYT
513     75044 ORA I * 44
514      5046 STA I * 46
```

## 4. A value stored into a whole BYTES (FI1 to FI4)

`value =: bytes` gives EVERY element the value (the probe prints HHHHH for `72 =: five`).
PLANC-100 F writes a loop in line: a counter in a word of the stack element, the value
stored with `SBYT` in every round. A value that is more than a constant or a data-element
is worked out once into a word that is never used again (`buf(i) =: one`):

```
513    146157 COPY SA DX
514     50164 LDT * 164
515    142200 LBYT
516      4606 STA ,B - 172
517       607 STZ ,B - 171
520     54607 LDX ,B - 171
521    171000 SAT 0
522    141076 SKP DT GRE SX
523    124007 JMP * 7
524     44606 LDA ,B - 172
525     50154 LDT * 154
526    142600 SBYT
527    146575 COPY AD1 SX DA
530      4607 STA ,B - 171
531    124367 JMP * - 11
```

`x =: one` and `72 =: five` keep no word for the value:

```
642       611 STZ ,B - 167
643     54611 LDX ,B - 167
644    171000 SAT 0
645    141076 SKP DT GRE SX
646    124007 JMP * 7
647     45040 LDA I * 40
650     50031 LDT * 31
651    142600 SBYT
652    146575 COPY AD1 SX DA
653      4611 STA ,B - 167
654    124367 JMP * - 11
766       611 STZ ,B - 167
767     54611 LDX ,B - 167
770    171004 SAT 4
771    141076 SKP DT GRE SX
772    124007 JMP * 7
773    170510 SAA 110
774     50120 LDT * 120
775    142600 SBYT
776    146575 COPY AD1 SX DA
777      4611 STA ,B - 167
1000   124367 JMP * - 11
```

The loop takes two words while it lasts, the counter and one behind it that no instruction
names: the count word is 2 in FI2 (`72 =: one` alone) and 3 in FI3 (`buf(i) =: one` alone).
Refused (`BUGS.md` nd100 D34): BYTES that do not start at index 0, BYTES longer than 128,
a BYTES parameter or one declared in a routine, a constant that does not fit `SAA`.

## 5. A part of an array as an argument (SA1)

The descriptor - address for index 0, lowest index, highest index - is made in T, A, D,
stored into three words of the stack element with `STF`, loaded back with `LDF` and stored
into the new stack element. `len(bs(0:10))` and `len(bs(0:n - 1))`:

```
621    170412 SAA 12
622    144151 SWAP CLD SA DD
623     50162 LDT * 162
624     30606 STF ,B - 172
625     34606 LDF ,B - 172
626     54602 LDX ,B - 176
627     32006 STF ,X 6
647     45133 LDA I * 133
650    172777 AAA - 1
651    144151 SWAP CLD SA DD
652     50133 LDT * 133
653     30606 STF ,B - 172
654     34606 LDF ,B - 172
655     54602 LDX ,B - 176
656     32006 STF ,X 6
```

A lowest index that is a data-element is loaded after the highest (`bs(lo:n - 1)`); one
that has to be worked out comes first and waits in a word behind the three (`bs(lo + 1:15)`):

```
724     45056 LDA I * 56
725    172777 AAA - 1
726    146151 COPY SA DD
727     45054 LDA I * 54
730     50055 LDT * 55
731     30606 STF ,B - 172
732     34606 LDF ,B - 172
733     54602 LDX ,B - 176
734     32006 STF ,X 6
1024    45357 LDA I * - 21
1025   172401 AAA 1
1026     4611 STA ,B - 167
1027   170417 SAA 17
1030   146151 COPY SA DD
1031    44611 LDA ,B - 167
1032    50353 LDT * - 25
1033    30606 STF ,B - 172
1034    34606 LDF ,B - 172
1035    54602 LDX ,B - 176
1036    32006 STF ,X 6
```

A highest index that does not fit `SAA` (`bs(2:300)`), two parts in one call (the same
three words, X loaded once), a word array (`ia(2:4)`):

```
1056    44141 LDA * 141
1057   146151 COPY SA DD
1060   170402 SAA 2
1061    50324 LDT * - 54
1062    30606 STF ,B - 172
1063    34606 LDF ,B - 172
1064    54602 LDX ,B - 176
1065    32006 STF ,X 6
1105    45275 LDA I * - 103
1106   172777 AAA - 1
1107   144151 SWAP CLD SA DD
1110    50275 LDT * - 103
1111    30606 STF ,B - 172
1112    34606 LDF ,B - 172
1113    54602 LDX ,B - 176
1114    32006 STF ,X 6
1115    45266 LDA I * - 112
1116   144151 SWAP CLD SA DD
1117    50266 LDT * - 112
1120    30606 STF ,B - 172
1121    34606 LDF ,B - 172
1122    32011 STF ,X 11
1142   170404 SAA 4
1143   146151 COPY SA DD
1144   170402 SAA 2
1145    50237 LDT * - 141
1146    30606 STF ,B - 172
1147    34606 LDF ,B - 172
1150    54602 LDX ,B - 176
1151    32006 STF ,X 6
```

A part of a BYTES parameter takes the address word of the parameter's own descriptor, and
BYTES with an odd lowest index its word for index 0 (`s(0:k)`, `b1(1:n - 2)`):

```
555     44611 LDA ,B - 167
556    144151 SWAP CLD SA DD
557     50606 LDT ,B - 172
560     30613 STF ,B - 165
561     34613 LDF ,B - 165
562     54602 LDX ,B - 176
563     32006 STF ,X 6
1232    45033 LDA I * 33
1233   172776 AAA - 2
1234   146151 COPY SA DD
1235   170401 SAA 1
1236    50030 LDT * 30
1237    30606 STF ,B - 172
1240    34606 LDF ,B - 172
```

## 6. Data-elements declared between the routines (DP1)

A data-element of the module lies where it is declared: straight behind the address words
of the routine in front of it, and those behind the last routine in front of the eight
zero words of the main program. `a` at 456, `r1`, then `b` and the text `t1` (470-474),
`r2`, then `c`, an array and BYTES (507-514), `r3`, then `d` (526):

```
456        24 LNF 7
456         1 STZ * 1
457    146547 COPY AD1 SL DX
460    135005 JPL I * 5
461         0 STZ *
462     45004 LDA I * 4
463    172412 AAA 12
464    135003 JPL I * 3
465        20 REF 5ENTR
466         2 LR 456
467        20 REF 5LEAV
470         6 AFR 1,461
470        24 LNF 13
470         2 STZ * 2
471     72145 AND ,X 145
472     74164 ORA * 164
473     20157 STD * 157
474     67145 SUB ,X I * 145
475    146547 COPY AD1 SL DX
476    135005 JPL I * 5
477         0 STZ *
500     45004 LDA I * 4
501     61004 ADD I * 4
502    135004 JPL I * 4
503        20 REF 5ENTR
504         2 LR 456
505         2 LR 470
506        20 REF 5LEAV
507         6 AFR 1,477
507         1 LF 3 STZ * 3
510        11 AFL 3
513        24 LNF 10
513       170 STZ * 170
514     74572 ORA ,B 172
515    146547 COPY AD1 SL DX
516    135005 JPL I * 5
517         0 STZ *
520     44606 LDA ,B - 172
521     61003 ADD I * 3
522    135003 JPL I * 3
523        20 REF 5ENTR
524         2 LR 507
525        20 REF 5LEAV
526         6 AFR 2,517
526         1 LF 4 STZ * 4
527        11 AFL 10
537        14 MAIN MAIN
537        24 LNF 3
537    171400 SAX 0
```

## 7. Three rules of the register memory found in the chat sources

- **A is still known behind a load of T, also through X** (`LDT ,X I`; RM1): `ia(t) =: h ;
  IF h > ib(t) THEN ib(t) =: h ENDIF ; h RETURN` has no load of h behind the ENDIF.
- **A word of the descriptor of an array parameter (MININDEX, MAXINDEX) is no
  data-element to the real compiler**: it is loaded again where a parameter is not (HN8,
  476-502), and `v + MAXINDEX(s,1)` loads the word first and adds v (RM2, 474-475).
- **X and A are joined at the label in the middle of a condition with AND and OR**: `IF st
  >< 0 AND (st < 11 OR st > 16) THEN show('abc', st)` behind a call that copied a WRITE
  parameter back has no `LDX ,B - 176` in the THEN part (RM2).

## 8. Open: which word of 5LEAV an early RETURN takes (PQ2)

`BUGS.md` nd100 D36. The routine `histOpen` of the chat server, alone in the probe PQ2. In
the real object the early `hdev(t) RETURN` takes a word of 5LEAV in the LAST list of the
routine, 126 words on, though one stands in the list in the middle, nearer; the last `JPL
I` takes the one in the middle. Ours lets the early call keep the word in the middle and
writes no word of 5LEAV in the last list: in our first count the last list is out of its
reach. The lines of the real listing with 5LEAV:

```
531        20 REF 5LEAV
542        20 REF 5LEAV
736        20 REF 5LEAV
756        20 REF 5LEAV
1154       20 REF 5LEAV
1167       20 REF 5LEAV
```

Five other shapes with a list in the middle are the real object (PQ1). What differs in
`histOpen`: the list in the middle stands between the load of a BOOLEAN and the jump on it
(`LDA ,B failed ; JMP round the list ; ... ; JAZ`). The cause is not found.
