# BOOLEAN, arrays and BYTES on the ND-100: what PLANC-100 F writes

`src/be-nd100/emit100_data.inc` cites this file as "DP n". Every listing line is copied from
a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the object the real PLANC-100 F
wrote for `tests/oracle100/NAME.PLNC` (run `tools/oracle/run-probes100.sh` on the probe; the
file is `NAME/NAME.CODE` in the output directory). Addresses and words are octal; listing
addresses are one higher than load addresses. Measured 2026-10-12 on the probes DB1 to DB6
(BOOLEAN) and DA1 to DA9 (arrays and BYTES).

What is built is marked **built**; what is measured and not built says so and names its
`BUGS.md` entry. Nothing here was taken from the ND-500 back end: where the two machines
differ the difference is named.

## 1. BOOLEAN

### 1.1 A BOOLEAN is one word, 1 or 0 - built

A BOOLEAN data-element, parameter, in-value, out-value and local is loaded, stored and
passed like an INTEGER word.

```
526  170401 SAA 1               TRUE =: r                                   DB1
527    5142 STA I * 142
530    1141 STZ I * 141         FALSE =: r      (0 =: place is STZ, as for an INTEGER)
531   45136 LDA I * 136         p =: r
532    5137 STA I * 137
522  170401 SAA 1               TRUE =: f       (f a WRITE parameter)       DB4
523    4606 STA ,B - 172
1024 170401 SAA 1               num(TRUE)       an argument                 DB4
1026   6006 STA ,X 6
1127   2006 STZ ,X 6            num(FALSE)
```

The ND-500 keeps a BOOLEAN in four bytes (`docs/be-nd500/code-patterns.md` 5). The front
end takes the size from the BOOL column of the table in `src/fe/layout.inc`
(`bool_size` in `src/fe/lower.c`).

### 1.2 A relation as a value: the jump of the condition, then 1 or 0 - built

```
510   45155 LDA I * 155         a < b =: p                                  DB1
511  143065 SKP DA LST ST
512  124003 JMP * 3
513  170401 SAA 1
514  124002 JMP * 2
515  170400 SAA 0
516    5151 STA I * 151
650   45015 LDA I * 15          a >< 0 =: q     the jump on A, as in an IF  DB1
651  131003 JAZ * 3
652  170401 SAA 1
653  124002 JMP * 2
654  170400 SAA 0
655    5013 STA I * 13
465   44606 LDA ,B - 172        v > 0 RETURN                                DB4
466  143050 SKP LST SA
467  124003 JMP * 3
470  170401 SAA 1
471  124002 JMP * 2
472  170400 SAA 0
473  135002 JPL I * 2
```

The skip and its jump are exactly those of `IF` (`docs/be-nd100/emitter-patterns.md` PT 7,
`byte-rules.md` 1.8). PLANC-500 G has an instruction that gives the BOOLEAN; the ND-100 has
none.

What the real compiler knows behind such a value (these are rules of the register memory,
built in `emit100_regs.inc` and `emit100_data.inc`):

| probe, lines | source | code | what it shows |
|---|---|---|---|
| DB1 505-520 | `5 =: b` `a < b =: p` `a = b =: q` | `SAA 5 ; STA I b ; COPY SA DT ; LDA I a ; SKP DA LST ST ... STA I p ; LDA I a ; SKP DA EQL ST` | `COPY SA DT` with b in A leaves b known in T; and T is still known behind the two places the value jumps to - no second `LDT I b` |
| DB1 630-631 | `a >= b =: p` `IF p` | `... STA I p ; JAZ` | A holds p behind the store, as for an INTEGER |

### 1.3 NOT as a value: bit 0 of A is turned - built

```
563   45101 LDA I * 101         NOT p =: r                                  DB2
564  174405 BSET BCM 0 DA
565    5101 STA I * 101
615..623                        NOT (a < b) =: r     the relation a < b as in 1.2,
624  174405 BSET BCM 0 DA                            THEN the bit is turned         DB3
501   44606 LDA ,B - 172        NOT f RETURN                                DB4
502  174405 BSET BCM 0 DA
```

As a value the relation is not turned round. As a condition it is (1.6).

### 1.4 AND and OR as a value: both sides are worked out - built

```
512   71153 AND I * 153         p AND q =: r      (p is known to be in A)   DB2
513    5153 STA I * 153
536   45126 LDA I * 126         p OR q =: r                                 DB2
537   75126 ORA I * 126
540    5126 STA I * 126
511    4607 STA ,B - 171        @ AND f =: loc    (@ is in A on entry)      DB4
512   70606 AND ,B - 172
513    4610 STA ,B - 170
650..656                        p AND a < b =: r  the relation first,
657   71012 AND I * 12                            then AND with the data-element   DB3
720   45356 LDA I * - 22        p AND NOT q =: r                            DB3
721  174405 BSET BCM 0 DA
722   71347 AND I * - 31
510..515                        a < b AND b < 9 =: p     the left relation,
516    4606 STA ,B - 172                                 into a word of the stack element,
517..525                                                 the right relation,
526   70606 AND ,B - 172                                 AND with the word           DB3
552..571                        a > b OR b = 5 =: q      the same with ORA ,B - 172  DB3
```

The order is the one of `+` (`emitter-patterns.md` PT 4): a data-element on the right is
the operand; a data-element on the left and something worked out on the right: the right
side first, then the operation with the left; two sides that are both worked out: the left
waits in a word of the stack element.

Behind `TRUE =: p ; FALSE =: q` the `p AND q` has no `LDA I p` (DB2 507-512): `STZ I q`
does not make the compiler forget what A holds. Built in `regs_ref`.

Not measured, refused: XOR between BOOLEANs; a constant as an operand; a call or a store
among the operands.

### 1.5 A BOOLEAN as a condition: a jump on A - built

```
533   45134 LDA I * 134         IF p THEN ... ELSE                          DB1
534  131004 JAZ * 4             to the ELSE part when p is 0
601   45067 LDA I * 67          IF NOT q THEN ... ENDIF                     DB1
602  131403 JAF * 3             past the group when q is not 0
1050  45221 LDA I * - 157       DO WHILE p                                  DB3
1051 131014 JAZ * 14
1000 135352 JPL I * - 26        IF pos(a) THEN      the call,               DB4
1001 135352 JPL I * - 26                            its error exit,
1002 131004 JAZ * 4                                 the jump on the out-value
532   44606 LDA ,B - 172        IF f THEN 1 RETURN ENDIF     (f a parameter) DB4
533  131003 JAZ * 3
661  140005 SKP DA EQL          IF NOT p THEN <more than 127 words>         DB6
662  125073 JMP I * 73          the long form: the skip on A, a jump through a word
```

The long form for "jump when it is 0" (`SKP DA UEQ ; JMP I`, 142005B) was measured for an
INTEGER compared with 0 (PZ3, `byte-rules.md` 1.8), not for a BOOLEAN; the back end writes
that form.

### 1.6 NOT in a condition: the jump is turned round, nothing is worked out - built

```
763   45277 LDA I * - 101       IF NOT (a < b) THEN ... ELSE                DB2
764   51277 LDT I * - 101
765  141065 SKP DA GRE ST       no jump when a >= b
766  124004 JMP * 4
```

### 1.7 AND and OR in a condition: the right side only if it is needed - built

```
610   45054 LDA I * 54          IF p AND q THEN ... ELSE                    DB2
611  131006 JAZ * 6             p is 0: to the ELSE part
612   45053 LDA I * 53
613  131004 JAZ * 4             q is 0: to the ELSE part
635   45027 LDA I * 27          IF p OR q THEN ... ELSE                     DB2
636  131403 JAF * 3             p is not 0: into the THEN part
637   45026 LDA I * 26
640  131004 JAZ * 4             q is 0: to the ELSE part
701   45361 LDA I * - 17        IF a < b AND b < 9                          DB2
702   51361 LDT I * - 17
703  143065 SKP DA LST ST
704  124010 JMP * 10            to the ELSE part
705  146165 COPY ST DA          b is known to be in T: it is loaded from T
706  171011 SAT 11
707  143065 SKP DA LST ST
710  124004 JMP * 4
732..741                        IF a > b OR b = 5: SKP DT GRE SA ; JMP *5 (into THEN) ;
                                COPY ST DA ; SAT 5 ; SKP DA EQL ST ; JMP (to ELSE)   DB2
773   45276 LDA I * - 102       IF p AND q OR r                             DB3
774  131003 JAZ * 3             p is 0: on to r
775   45301 LDA I * - 77
776  131403 JAF * 3             q is not 0: into the THEN part
777   45301 LDA I * - 77
1000 131004 JAZ * 4             r is 0: to the ELSE part
1022..1025                      IF NOT p OR NOT q: LDA I p ; JAZ (into THEN) ; LDA I q ;
                                JAF (to ELSE)                                        DB3
```

`COPY ST DA` (146165B) for a data-element that T holds is a rule of the register memory
found here; built in `eval` (`emit100.c`, case IRX_VAR).

### 1.8 OUTPUT of a BOOLEAN: one word at X+12B and 5UTBO - built

```
501  170401 SAA 1               OUTPUT(1,'B5',p)                            DB5
502   54602 LDX ,B - 176
503    6006 STA ,X 6            the device
504  170401 SAA 1               the format: highest index 1,
505  144151 SWAP CLD SA DD      lowest index 0,
506   50037 LDT * 37            address
507   32007 STF ,X 7
510   45034 LDA I * 34          the value: ONE word
511    6012 STA ,X 12
512  135034 JPL I * 34          -> REF 5UTBO
513  135034 JPL I * 34          -> REF 5ERET
536  170401 SAA 1               OUTPUT(1,'B5',TRUE)
537    6012 STA ,X 12
```

A number takes two words there (`STD ,X 12`, `emitter-patterns.md` PT 8). The program
prints `T` and `F`, with no blanks for the width 5. A call inside the value was not
measured and is refused.

### 1.9 What does not match yet

- DB3: one word. `c < 3 =: p` at 1063 is `STA I * - 172`, which takes the word `LR 461`
  written at 671, 122 words back - and the real compiler ALSO wrote a second `LR 461` at
  1102, in the list behind. Nine jumps on A (JAZ, JAF) stand between 671 and 1063. A
  cause that fits and is NOT proven: counted with the two-word forms of those nine
  jumps, 671 is 131 words back and out of reach, so the word went on the list; when the
  short forms were known the old word was in reach and the instruction was aimed at it.
  Ours aims at the word of the list it wrote (`STA I * 17`). Not built: `BUGS.md` nd100
  D11.

## 2. Arrays and BYTES

### 2.1 An element is reached through X and a word with the address for index 0 - built

```
512  171403 SAX 3               ia(3) =: x      ia(1:5) at 461                  DA1
513   47165 LDA ,X I * 165      -> LR 460: the address ia would have for index 0
514    5165 STA I * 165
552  170405 SAA 5               5 =: ia(i)      the value, the index, the store
553   55132 LDX I * 132
554    7124 STA ,X I * 124
555  170407 SAA 7               7 =: iz(0)      iz(0:4) at 466: -> LR 466
556  171400 SAX 0
557    7130 STA ,X I * 130
512   54611 LDX ,B - 167        v(k) RETURN     v an array parameter:           DA3
513   47606 LDA ,X I ,B - 172   through the first word of its descriptor
522   44612 LDA ,B - 166        w =: v(k)
523   54611 LDX ,B - 167
524    7606 STA ,X I ,B - 172
```

So the lowest index costs nothing at run time. The address word of an array is one word
for all its users, like the address of a data-element (`byte-rules.md` 2, P1); `x` at 460
and "ia for index 0" at 460 are two words of the list (DA1 702, 703).

### 2.2 A BYTES element: LBYT and SBYT - built

X holds the index, T the WORD address for index 0, the byte is in A. Two bytes to a word,
the first in the high byte. LBYT gives a word from 0 to 255.

```
507  171403 SAX 3               s(3) =: ch                                      DA2
510   50167 LDT * 167           -> LR 461, the address of s(0:9)
511  142200 LBYT
512    5166 STA I * 166
625  170570 SAA 170             #x =: t(0)      the value, the index, T, the store
626  171400 SAX 0
627   50063 LDT * 63
630  142600 SBYT
533   54611 LDX ,B - 167        b(k) RETURN     b a BYTES parameter             DA3
534   50606 LDT ,B - 172
535  142200 LBYT
```

**The value of a BYTES element is a word.** `s(i) + 200 =: x` with `s(i)` = 99 gives 299
(DA7 1521-1525: `LDX I i ; LDT * ; LBYT ; ADD * ; STA I x`). PLANC-500 G adds in one byte
there and gives 43. The front end widens the element where it is read
(`lower_expr`, N_INDEX, in `src/fe/lower.c`). A relation with a BYTES element is "without
sign" (DA7 1673-1677: `LDX I i ; LDT * ; LBYT ; SAT 141 ; SKP DT MLST SA`).

### 2.3 The index into X - built

| the index | code | probe, lines |
|---|---|---|
| a constant from -128 to 127 | `SAX c` | DA1 512; DA6 567 `SAX - 2` |
| another constant | `LDX * n` (a word with the constant) | DA7 1313 `big(200)` |
| a data-element | `LDX I * n` | DA1 553 |
| a parameter or local | `LDX ,B d` | DA3 512 |
| a data-element A is known to hold | `COPY SA DX` | DA1 531-533 `2 =: i ; ia(i)`; DA8 1366-1367 `b(@)` |
| data-element + or - a constant | `LDX I i ; AAX c` | DA1 563-564, 657-660 |
| an element of a word array | its own index, `LDX ,X I * n` | DA1 741-744 `ia(ia(2) - 16)`: `SAX 2 ; LDX ,X I ; AAX - 20 ; LDA ,X I` |
| anything else | the value into A, `COPY SA DX` | DA7 1172-1174 `ia(i * 2)`; 1213-1215 `ia(i + j)`: `LDA I i ; ADD I j ; COPY SA DX` |

The first seven leave A as it is.

### 2.4 An array or BYTES parameter: a descriptor of three words - built

The parameter takes three words of the stack element: the address index 0 would have,
the lowest index, the highest index. The next parameter comes after them.

```
474   44607 LDA ,B - 171        MININDEX(v,1) RETURN                            DA3
503   44610 LDA ,B - 170        MAXINDEX(v,1) RETURN
556   44610 LDA ,B - 170        MAXINDEX(b,1) - MININDEX(b,1) + 1 RETURN
557   64607 SUB ,B - 171
560  172401 AAA 1
```

The caller writes them with one `STF ,X k` (T, A, D):

```
647  170405 SAA 5               lo(ia)          ia(1:5)                         DA3
650  146151 COPY SA DD          the highest index into D
651  170401 SAA 1               the lowest into A
652   50165 LDT * 165           the address for index 0 into T
653   54602 LDX ,B - 176
654   32006 STF ,X 6
1002 170411 SAA 11              at(s, 2)        s(0:9): a lowest index of 0     DA3
1003 144151 SWAP CLD SA DD      the highest into D, A := 0
1004  50047 LDT * 47
1005  54602 LDX ,B - 176
1006  32006 STF ,X 6
1007 170402 SAA 2               the next parameter is word 11B of the new element
1010   6011 STA ,X 11
1414  44170 LDA * 170           hi(big)         big(0:299): 299 from a word     DA8
1415 144151 SWAP CLD SA DD
1440 170403 SAA 3               lo(neg)         neg(-3:3)                       DA8
1441 146151 COPY SA DD
1442 170775 SAA - 3
1536 170402 SAA 2               at(2, s)        behind another argument:        DA8
1537  54602 LDX ,B - 176
1540   6006 STA ,X 6
1541 170411 SAA 11
1542 144151 SWAP CLD SA DD
1543  50060 LDT * 60
1544  32007 STF ,X 7            no second LDX
614   34606 LDF ,B - 172        el(v, 2)        v is itself a parameter:        DA3
615   54602 LDX ,B - 176        the three words are loaded with LDF
616   32006 STF ,X 6
576   34606 LDF ,B - 172        OUTPUT(1,'A4',b)    b a BYTES parameter         DA3
577   32012 STF ,X 12
```

A text as an argument is the descriptor of the text: `blen('hello')` is `SAA 4 ; SWAP CLD
SA DD ; LDT * (the text) ; LDX ,B - 176 ; STF ,X 6` (DA3 1123-1127), the text behind the
routine's address words as for OUTPUT. A WRITE array parameter is passed the same way and
nothing is copied back (DA3 `put`).

On the ND-500 a descriptor is three words of four bytes; on the ND-100 three words of two
(`frame_desc` in the table of `src/fe/layout.inc`).

Not measured, refused: a part of an array `name(lo:hi)` as an argument; a lowest index
that does not fit `SAA`.

### 2.5 No bounds are checked

`6 =: i ; ia(i) =: x` with `ia(1:5)` reads the word behind the array, `7 =: ia(i)` writes
it, and `ia(0)` is the word in front (probe DA4 prints 99, 7, 99; the data-element declared
after the array held 99). The compiler has an option `ARRAY-INDEX-CHECK`
(`tools/oracle/README-ND100.md`); it was not switched on and what it adds is not measured.

### 2.6 An array declared inside a routine - measured, NOT built (BUGS.md nd100 D13)

Probe DA5: `INTEGER ARRAY : loc(1:4)`, `BYTES : lb(0:5)`, `INTEGER : k` in a routine
`VOID,INTEGER`.

```
457  146547 COPY AD1 SL DX
460  135040 JPL I * 40          -> REF 5ENTR
461       0                     the count word, made 14B = 12 words by "AFR 14,461"
462  146135 COPY SB DA          A := B
463  172400 AAA 0               made "AAA - 165" by "AFR 213,463":
                                A := B - 165B, word 13B of the element
464    4610 STA ,B - 170        the word of lb
465  172402 AAA 2               A := B - 163B, word 15B
466    4607 STA ,B - 171        the word of loc
471  170405 SAA 5               5 =: loc(1)
472  171401 SAX 1
473    7607 STA ,X I ,B - 171   through the word of loc
477  170541 SAA 141             #a =: lb(0)
500  171400 SAX 0
501   50610 LDT ,B - 170        through the word of lb
502  142600 SBYT
```

| word of the element | B offset | what |
|---|---|---|
| 6 | -172 | the value word (the routine has an out-value) |
| 7 | -171 | the address `loc` would have for index 0 |
| 10B | -170 | the address of `lb` (its index 0) |
| 11B | -167 | `k` |
| 12B | -166 | a waiting value |
| 13B..15B | | `lb(0:5)`, three words |
| 16B..21B | | `loc(1:4)`, four words |

So a local array is ONE word among the locals, filled on entry with the address for index
0, and its elements lie behind the words for waiting values - which is why the two `AAA`
are filled in by `AFR` groups after the routine is compiled. In this probe the array
declared second lies first. An element is reached like an element of an array parameter.
Not built: the front end lays a local array out in place, among the locals.

`loc(1) + loc(k) + lb(k)` there is `SAX 1 ; LDA ,X I ,B - 171 ; LDX ,B - 167 ; ADD ,X I ,B
- 171 ; LDT ,B - 170 ; STA ,B - 166 ; LBYT ; ADD ,B - 166` (507-516): a BYTES element as
the RIGHT side of `+` with something worked out on the left - T is loaded, A waits in a
word, LBYT, then the operation. Not built (refused: a BYTES element is never an operand
while A is in use).

### 2.7 Where a BYTES data-element lies - even lowest index built, odd one NOT (D13)

Probe DA6, load addresses from the listing:

| declaration | words | address word used | what it shows |
|---|---|---|---|
| `b1(1:4)` | 3 (457-461) | `LR 457` | an unused byte in front |
| `b2(2:5)` | 2 (463-464) | `LR 462` | the address for index 0 is one word in front |
| `b3(3:3)` | 1 (466) | `LR 465` | the byte is the low byte of the word |
| `b5(0:4) := 'abcde'` | 3 (476-500) | | 060542B 061544B 062400B |
| `b6(1:3) := 'xyz'` | 2 (502-503) | | 000170B 074572B: the `x` in the LOW byte |
| `n1(-2:2)` INTEGER | 5 (470-474) | | `SAX - 2 ; STA ,X I` (567-570) |

Rule: the byte of index k is byte k counted from the address word, so the area starts at
the word that holds the byte of the lowest index: words = hi/2 - lo/2 + 1. A negative
bound of BYTES is `*** WARNING - NEGATIVE BOUND ILLEGAL`. The descriptor of `b1(1:4)` in
OUTPUT is `SAA 4 ; COPY SA DD ; SAA 1 ; LDT * ; STF ,X 12` (603-607).

Our front end gives BYTES `(hi - lo + 2) / 2` words, which is the same for an even lowest
index and one word short when both bounds are odd. BYTES with an odd lowest index is
refused by the back end (`emit_data`), never written with the wrong size.

### 2.8 An element as the operand of an operator - built for word elements

```
603   55102 LDX I * 102         ia(i) + iz(4) =: x                              DA1
604   47074 LDA ,X I * 74
605  171404 SAX 4
606   63101 ADD ,X I * 101
1334  55020 LDX I * 20          x + ia(i) =: x      the ELEMENT first,          DA7
1335  47021 LDA ,X I * 21
1336  61021 ADD I * 21          then + x
1375  45362 LDA I * - 16        x - ia(i) =: x                                  DA7
1376  55356 LDX I * - 22
1377  67357 SUB ,X I * - 21
1415..1417                      x * ia(i): LDX I i ; LDA ,X I ia ; MPY I x      DA7
1435..1441                      x / ia(i): LDA I x ; SAD SHR 20 ; LDX I i ;
                                LDT ,X I ia ; RDIV ST                           DA7
1457..1462                      x + s(i): LDX I i ; LDT * ; LBYT ; ADD I x      DA7
762   55323 LDX I * - 55        IF ia(i) > iz(4)                                DA1
763   47315 LDA ,X I * - 63
764  171404 SAX 4
765   53322 LDT ,X I * - 56
766  143056 SKP DT LST SA
```

So for `+` and `*` a data-element beside an element is the operand and the element is
loaded; an element on the right of `-`, `/` and a relation is the operand of `SUB ,X I` /
`LDT ,X I`, when its index does not need A.

### 2.9 A store into an element - the measured shapes built

```
655..661   x + 1 =: ia(j - 1)   LDA I x ; AAA 1 ; LDX I j ; AAX - 1 ; STA ,X I       DA1
717..720   0 =: iz(i)           LDX I i ; STZ ,X I                                   DA1
721..722   0 =: iz(1)           SAX 1 ; STZ ,X I                                     DA1
1234..1244 x + 1 =: ia(i * 2)   LDA I x ; AAA 1 ; STA ,B t1 ; LDA I i ; SHA 1 ;
                                STA ,B t2 ; LDA ,B t1 ; LDX ,B t2 ; STA ,X I         DA7
1651..1654 ia(i) =: ia(j)       LDX I i ; LDA ,X I ; LDX I j ; STA ,X I              DA7
574..577   ch =: s(0)           LDA I ch ; SAX 0 ; LDT * ; SBYT                      DA2
643..646   0 =: t(3)            SAX 3 ; LDT * ; SAA 0 ; SBYT     the 0 comes LAST    DA2
1625..1633 x =: s(i + j)        LDA I i ; ADD I j ; STA ,B t ; LDA I x ; LDX ,B t ;
                                LDT * ; SBYT                                         DA7
1542..1550 s(j) + 1 =: s(i)     LDX I j ; LDT * ; LBYT ; AAA 1 ; LDX I i ; LDT * ;
                                SBYT            T is loaded again for the store      DA7
```

Refused, because no probe had them: the constant 0 with an index that needs A; a word
element with a constant or a data-element as the value and an index that needs A; a BYTES
element with a constant or a worked-out value and an index that needs A; a call or a store
in the value.

### 2.10 X as an index is remembered - built (was open as D14)

After `LDX I i` (or `COPY SA DX` with i in A) the real compiler knows that X holds the
data-element i and writes no second load. `ia(j) =: iz(i) ; iz(i) + 1 =: iz(i)` has one
`LDX I i` for three uses, over the store through X; `#B =: s(i) ; s(i + 1) =: x` goes on
with `AAX 1` (DA9, on the `must` list since this was built). More of it, each line
measured on the probes EL1 and EM2 (`tests/oracle100`, both on the `must` list):

The end of a FOR whose last statement used the control variable as an index has no `LDX
I i`: `FOR i IN 0:4 DO i * 3 =: ia(i) ENDFOR` (EL1):

```
544      1141 STZ I * 141
545     45140 LDA I * 140
546    120140 MPY * 140
547     55136 LDX I * 136
550      7137 STA ,X I * 137
551    146575 COPY AD1 SX DA
552      5133 STA I * 133
553    171004 SAT 4
554    140067 SKP DX EQL ST
555    124370 JMP * - 10
```

Kept over a whole division and over SBYT: `tl / 256 =: buf(at) ; tl MOD 256 =: buf(at +
1)` (EM2) - the second statement has `AAX 1` and no load:

```
523     45165 LDA I * 165
524    154760 SAD SHR 20
525     50165 LDT * 165
526    141660 RDIV ST
527     55162 LDX I * 162
530     50163 LDT * 163
531    142600 SBYT
532     45156 LDA I * 156
533    154760 SAD SHR 20
534     50160 LDT * 160
535    141660 RDIV ST
536    146115 COPY SD DA
537    173401 AAX 1
540     50153 LDT * 153
541    142600 SBYT
```

After `AAX` the index is no longer known: `0 =: buf(at + 1) ; #C =: buf(at + 2)` loads X
again for the second (EM2):

```
606    173401 AAX 1
607     50104 LDT * 104
610    170400 SAA 0
611    142600 SBYT
612     55077 LDX I * 77
613    173402 AAX 2
614    170503 SAA 103
615     50076 LDT * 76
616    142600 SBYT
```

Given up at a store into the data-element, and at a call; kept over an IF. `3 =: n ;
ia(n) =: k ; ib(n) + k =: k ; n + 1 =: n ; ia(n) =: k ; nop(1) ; ib(n) =: k ; IF k > 0
THEN 1 =: ia(n) ENDIF ; ib(n) =: k` (EL1):

```
567    170403 SAA 3
570      5121 STA I * 121
571    146157 COPY SA DX
572     47115 LDA ,X I * 115
573      5117 STA I * 117
574     63114 ADD ,X I * 114
575      5115 STA I * 115
576    146575 COPY AD1 SX DA
577      5112 STA I * 112
600    146157 COPY SA DX
601     47106 LDA ,X I * 106
602      5110 STA I * 110
603    170401 SAA 1
604     54602 LDX ,B - 176
605      6006 STA ,X 6
606    135105 JPL I * 105
607    135105 JPL I * 105
610     55101 LDX I * 101
611     47077 LDA ,X I * 77
612      5100 STA I * 100
613    143050 SKP LST SA
614    124003 JMP * 3
615    170401 SAA 1
616      7071 STA ,X I * 71
617     47071 LDA ,X I * 71
620      5072 STA I * 72
```

Two more things stand in those lines. `ib(n) + k =: k` with k in A is `ADD ,X I` (574):
the element is added to A, k is not loaded again. And `n + 1 =: n` with n in X and not in
A is `COPY AD1 SX DA` (576): A := X + 1, the instruction the end of a FOR has.

The rule and its limits are at the top of `src/be-nd100/emit100_idx.inc`: the memory is
answered by reading every line written since the load (the way `emit100_rec.inc` asks
for a record's address), so anything this back end does not know makes X unknown. A
store into an ARRAY ELEMENT does not give it up, as measured; with an index outside the
bounds such a store could hit the index itself - the manual does not define that
program, and nothing checks an index (2.5).

A store into an element of a word array of the module also leaves A known: `k =: ia(at +
1) ; k + 1 =: ia(at + 2)` has `AAA 1` straight behind the store (EM2; `regs_ref` in
`emit100_regs.inc`):

```
636    173401 AAX 1
637     45056 LDA I * 56
640      7062 STA ,X I * 62
641    172401 AAA 1
642     55047 LDX I * 47
643    173402 AAX 2
644      7056 STA ,X I * 56
```

### 2.11 MOD - built

`a MOD b` is the division and then `COPY SD DA`: RDIV ST leaves the remainder in D. `tl
MOD 7 =: k`, `k MOD at =: k`, and a divisor that is worked out, `tl MOD (at + 3) =: k`
(EM1; the program prints -1 for `-7 MOD 3`):

```
523     45142 LDA I * 142
524    154760 SAD SHR 20
525    171007 SAT 7
526    141660 RDIV ST
527    146115 COPY SD DA
530      5137 STA I * 137
545     45122 LDA I * 122
546    154760 SAD SHR 20
547     51117 LDT I * 117
550    141660 RDIV ST
551    146115 COPY SD DA
552      5115 STA I * 115
635     45031 LDA I * 31
636    172403 AAA 3
637      4606 STA ,B - 172
640     45025 LDA I * 25
641    154760 SAD SHR 20
642     50606 LDT ,B - 172
643    141660 RDIV ST
644    146115 COPY SD DA
645      5022 STA I * 22
```

MOD of two values that are never negative was not measured and is refused.

### 2.12 A store into an element: which comes first, the index or the value - built

A constant or a plain data-element stored into an element whose index is "data-element
+ or - a constant" is written index first; with a plain data-element or a constant as
the index, and with a value that is worked out, the value comes first (EM2):

```
602    170501 SAA 101
603     55106 LDX I * 106
604     50107 LDT * 107
605    142600 SBYT
612     55077 LDX I * 77
613    173402 AAX 2
614    170503 SAA 103
615     50076 LDT * 76
616    142600 SBYT
617     55072 LDX I * 72
620    173403 AAX 3
621     45074 LDA I * 74
622     50071 LDT * 71
623    142600 SBYT
633    170407 SAA 7
634     55055 LDX I * 55
635      7065 STA ,X I * 65
645     55044 LDX I * 44
646    173403 AAX 3
647     44054 LDA * 54
650      7052 STA ,X I * 52
651     45037 LDA I * 37
652     55037 LDX I * 37
653      7047 STA ,X I * 47
```

(602: `65 =: buf(at)`; 612: `#C =: buf(at + 2)`; 617: `k =: buf(at + 3)`; 633: `7 =:
ia(at)`; 645: `300 =: ia(at + 3)`; 651: `tl =: ia(at)`.) Read as one rule: an index that
needs AAX is worked out when the statement is reached, a plain index is loaded where it
is used, and a constant or a data-element as the value is loaded last.

### 2.13 An element stored into an element with such an index - measured, NOT built (D13)

When the value is itself an element (it needs X) and the target's index needs AAX, the
index is worked out first and SAVED with `STX` in a word of the stack element; then the
value; then `LDX` of the saved word. `FOR i IN 0:3 DO sb(i) =: sa(i + 2) ENDFOR` and, with
an index that needs A, `sb(i) =: sa(2 + i)` (EL2):

```
537     55140 LDX I * 140
540    173402 AAX 2
541     14606 STX ,B - 172
542     55135 LDX I * 135
543     50135 LDT * 135
544    142200 LBYT
545     54606 LDX ,B - 172
546     50133 LDT * 133
547    142600 SBYT
557    170402 SAA 2
560     61117 ADD I * 117
561      4606 STA ,B - 172
562     55115 LDX I * 115
563     50115 LDT * 115
564    142200 LBYT
565     54606 LDX ,B - 172
566     50113 LDT * 113
567    142600 SBYT
```

Word arrays the same, `ia(n) =: ib(n + 1)`; and with an index that needs AAX on BOTH
sides the two indexes are worked out and saved in the order written, value first: `ia(k
- 1) =: ib(n + 2)` with k in A (EL2):

```
603     55077 LDX I * 77
604    173401 AAX 1
605     14606 STX ,B - 172
606     55074 LDX I * 74
607     47074 LDA ,X I * 74
610     54606 LDX ,B - 172
611      7073 STA ,X I * 73
614    146157 COPY SA DX
615    173777 AAX - 1
616     14606 STX ,B - 172
617     55063 LDX I * 63
620    173402 AAX 2
621     14607 STX ,B - 171
622     54606 LDX ,B - 172
623     47060 LDA ,X I * 60
624     54607 LDX ,B - 171
625      7057 STA ,X I * 57
```

Ours refuses these (`a BYTES element whose index has to be worked out, stored into from
a constant or a value that has to be worked out`, and the word array's twin): the byte
copy loop of the chat sources (`operName(n) =: outBuf(2 + n)`) stops here. `BUGS.md`
nd100 D13.

### 2.14 What does not match yet

Nothing of this section: DA9 matches since 2.10 was built.

## 3. Packing by bits: RECORD PACKED and BOOLEAN ARRAY PACKED

Measured 2026-10-13 with `tests/oracle100/PKL1` - **the layout only**. The table of what the
program printed is `docs/measurements/packed-2026-10-13.md` section 8.

- A packed record is filled one 16-bit word at a time, from the top bit down. The widths are
  the ND-500's with INTEGER 16 bits and INTEGER1 and BYTE 8; a component that does not fit
  starts the next word; INTEGER4 is two whole words; BYTES or a record inside starts on a
  word. The record of RM 12004 lies exactly as the manual draws it.
- `BOOLEAN ARRAY PACKED`: one bit per element, element i is bit i counted from the top bit
  of the word element 0 would lie in; the array takes whole words ((1:16) is two words,
  (8:15) one).
- `INTEGER1 ARRAY PACKED (1:4)` and an enumeration `ARRAY PACKED (1:4)` are 6 bytes: one byte
  per element, the bytes numbered like the elements.

**Not measured: the code.** What PLANC-100 F writes to read or set a component of some bits
or an element of a row of bits, and what the descriptor of a row of bits holds as a
parameter, is not known. Ours lays packed records and rows of bits out as above
(`src/fe/layout.inc`, unit case `layout.packed_nd100`) and refuses every statement that
reaches a bit, a row of bits as a parameter, and any other `ARRAY PACKED` but BYTES
(`BUGS.md` A2). A component that is a whole word of a packed record compiles as a component
of any record does.

## 4. Records, pointers, arrays of other elements, two dimensions

These have a document of their own, written the same way: `docs/be-nd100/record-patterns.md`
(probes DR1 to DR7, DM1, DF1; the code is `src/be-nd100/emit100_rec.inc`). What is said in
2.6 and 2.7 above about arrays inside a routine and BYTES with an odd lowest index still
stands: measured, not built (`BUGS.md` nd100 D13).
