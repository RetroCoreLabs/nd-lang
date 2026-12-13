# BOOLEAN, arrays and BYTES on the ND-100: what PLANC-100 F writes

`src/planc/be-nd100/emit100_data.inc` cites this file as "DP n". Every listing line is copied from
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
end takes the size from the BOOL column of the table in `src/planc/fe/layout.inc`
(`bool_size` in `src/planc/fe/lower.c`).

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
(`lower_expr`, N_INDEX, in `src/planc/fe/lower.c`). A relation with a BYTES element is "without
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
(`frame_desc` in the table of `src/planc/fe/layout.inc`).

Not measured, refused: a part of an array `name(lo:hi)` as an argument; a lowest index
that does not fit `SAA`.

### 2.5 No bounds are checked

`6 =: i ; ia(i) =: x` with `ia(1:5)` reads the word behind the array, `7 =: ia(i)` writes
it, and `ia(0)` is the word in front (probe DA4 prints 99, 7, 99; the data-element declared
after the array held 99). The compiler has an option `ARRAY-INDEX-CHECK`
(`tools/oracle/README-ND100.md`); it was not switched on and what it adds is not measured.

### 2.6 An array declared inside a routine - built since round ten (BUGS.md nd100 D13)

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
Built in round ten: one frame word per array (`lower_local_array_100` in `src/planc/fe/lower.c`),
the entry code and the elements behind the waiting words (`src/planc/be-nd100/emit100_arrays.inc`);
what decides which array comes first is section 2.15.

**Round nine, two more probes (LA1, LA2; real object and program file in
`tests/nd100-golden`, on no list of the gate): the shapes the chat programs have.**
- LA1 is the chat client's `putNum`: `BYTES : scratch(0:3)` in a routine with the
  parameters `at`, `value` and the locals `v`, `n`, `i`. Frame words (B displacement, octal): -172
  `at`, -171 `value`, -170 the word of the out-value, -167 `v`, -166 `n`, -165 `i`, **-164 the pointer word of `scratch`**
  (declared behind the plain locals' words), -163 and -162 words for values that wait, and the
  two words of the elements at -161 and -160. Entry: `COPY SB DA ; AAA -161 ; STA ,B -164`
  (the `AAA` filled in after the routine); an element is `LDX ,B n ; LDT ,B -164 ; SBYT` and
  `LDX ,B t ; LDT ,B -164 ; LBYT` - through the pointer word like a BYTES parameter's.
- LA2 is the chat cache test's main program: `BYTES : txta(0:2), txtb(0:2)` declared in the
  main program, passed as arguments. The two pointer words are -172 and -171 and the elements
  follow each other behind the waiting words: `COPY SB DA ; AAA -166 ; STA ,B -172 ; AAA 2
  ; STA ,B -171` (txta at B-166, txtb two words on). **An array as an argument is `SAA
  hi ; SWAP CLD SA DD ; LDT ,B ptr ; LDX ,B -176 ; STF ,X k`**: the address word is loaded
  from the pointer word with `LDT ,B`, the bounds are constants. The main program has the
  same frame as a routine.
What is still needed to build them is in `BUGS.md` D13 (round nine): one frame word per array
and the elements behind `max_frame`.

`loc(1) + loc(k) + lb(k)` there is `SAX 1 ; LDA ,X I ,B - 171 ; LDX ,B - 167 ; ADD ,X I ,B
- 171 ; LDT ,B - 170 ; STA ,B - 166 ; LBYT ; ADD ,B - 166` (507-516): a BYTES element as
the RIGHT side of `+` with something worked out on the left - T is loaded, A waits in a
word, LBYT, then the operation. Not built (refused: a BYTES element is never an operand
while A is in use).

### 2.15 Arrays in a routine: the order, the entry code, the elements (round ten)

Probes `LV1` to `LVR` (INTEGER arrays and BYTES in a routine and in the main program, two
dimensions, a lowest index that is not 0, an in-value, a FOR, 101 words), `LA2` (BYTES of the
main program as arguments), `LVA` (a delta that does not fit `AAA`), `LVB` (INTEGER1, INTEGER2,
BOOLEAN), and the probes that fix the order: `LV8`, `LV9`, `LVC`, `LVD`, `LVE`, `LVH`, `LVP`,
`LVQ`. All are the real object and program file and stand on the `must` list. CHATCTST (twelve
BYTES in the main program) is the real object word for word.

**The entry code** (after the store of an in-value, before the first statement; in the main
program after the five words of `5INIT`): `COPY SB DA`, then `AAA 0` (made when the routine is
finished: B - 200B + the word the elements start at; the real object has an `AFR` group, ours
the number), then for each array in turn `AAA delta ; STA ,B pointer-word`, where `delta` is
the distance between the address-for-index-0 of this array and of the one before (the first
one counts from the start of the elements). A delta of 0 leaves the `AAA` out (LVQ); a delta
that does not fit `AAA` (more than 127 or less than -128) is `ADD * (a word of a list)` (LVA,
LV5 has no such delta: one array of 101 words). An in-value waits in word 4 of the head while
the entry code uses A: `STA ,B -174 ; <entry code> ; LDA ,B -174 ; STA ,B in-value-word`
(LVR).

**Where the elements lie**: behind the words for values that wait, behind every word the
routine ever takes (parameters, locals, handler words, FOR limits, waiting values) - the
count word behind `5ENTR` / `5INIT` covers them. An INTEGER array of n elements is n words,
`BYTES` is (highest / 2) - (lowest / 2) + 1 words (an odd lowest index leaves one byte unused
in front: LV3, `ob(1:4)` is 3 words); for two dimensions the lowest index is first * length
of the second + second, and the address-for-index-0 lies that many words (BYTES: half that)
in front of the first element.

**The order of the arrays - which one's elements come first - is NOT the order of the
declarations.** It is the order of a table of 64 places; the place of a name is

```
((first character * 8) XOR third character) AND 63
```

with the characters of the NAME IN UPPER CASE (the third character is 0 for a name of one or
two characters); the places go in rising order and within one place the older declaration
comes first. No other character matters, nor does the length of the name. Measured with 62
names in `LVC`/`LVD` (one array per name, the order read from the STA lines), 30 names in
`LVH`, 64 in `LVP` (every first character `a` to `h` with every third character `a b h i p q x
y`), `LVE`/`LVF`/`LVG` (names with one first character and different lengths), and DA5 (`lb`
before `loc`, declared the other way round). `tools/oracle` has no generator for these; the
fit was made with a script of the work folder (a search over the characters of the name gave no
other rule). The cause in PLANC-100 F - a hash table of 64 chains for the names of a block that
is walked from place 0 up - was not read from its code. The pointer words themselves lie in the
order of the declarations among the plain locals (LV1: `a` -170B, `p` -167B, `b` -166B).

**Built 2026-10-19:** arrays of 32-bit elements (E7; `measurements/local-arrays-32bit-nd100-2026-10-19.md`).

**Not built, refused by name**: arrays of records (D15), BYTES with a
negative lowest index (a warning of the real compiler), a start value (`INITIAL VALUE ILLEGAL
HERE` in the real compiler, probe `LVS`), more than 32767 words of elements (not measured; up to 1324 words built 2026-12-09,
probes `LBA`, `LBB`, `LBC`: the same code, only the deltas and the count word grow), a 32-bit in-value in
such a routine, a whole array of two dimensions as an argument.

### 2.7 Where a BYTES data-element lies - built (a negative odd lowest index refused, D13)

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

Built since 2026-10-13 for a lowest index above 0, with one and with two dimensions
(`place-patterns.md` section 1; probes DA6 and DA10 on the gate's `must` list): the
front end gives the data-element the unused byte (`fe_bytes_pad` in
`src/planc/fe/layout.inc`), the back end takes the word index 0 lies in (`bytes_index0`).
BYTES with a NEGATIVE odd lowest index is refused by the back end (`emit_data`), never
written with the wrong size.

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

Built since 2026-10-13 (probes EL3, EL4; `store-patterns.md`): the constant 0 with an
index that needs A; a word element with a constant or a data-element as the value and an
index that needs A; a BYTES element with a constant or a worked-out value and such an
index. Still refused, because no probe had them: a call or a store in the value; an
element whose index is `data-element + or - a constant` stored into an element whose
index needs A.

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

The rule and its limits are at the top of `src/planc/be-nd100/emit100_idx.inc`: the memory is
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

### 2.13 An element stored into an element with such an index - built (store-patterns.md)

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

Built 2026-10-13 (`elem_store` in `src/planc/be-nd100/emit100_data.inc`): these orders, the
ones of 2.9 and 2.12 and every other pairing of value and index follow from one rule -
each part is described first, and what stands in A or X is saved when something else
needs the register. The rule, with the probes EL3 and EL4, is `store-patterns.md`.

### 2.14 What does not match yet

Nothing of this section: DA9 matches since 2.10 was built.

## 3. Packing by bits: RECORD PACKED and BOOLEAN ARRAY PACKED

Measured 2026-10-13 on PLANC-100 F with the probes `tests/oracle100/PKL1` (the layout), `PKM1`
to `PKM9`, `PKN1` to `PKN7`, `PKO1` to `PKO3` and `PKP1`. The code is
`src/planc/be-nd100/emit100_packed.inc`, cited there as "DP 3.n". Every listing line below was
copied out of the `NAME.CODE` files by a script (the template names a probe and the first
instructions of a block; nothing was typed). Nothing here was taken from the ND-500: that
machine has instructions for a bit field and for one bit of a row; the ND-100 has neither.

Records used below. `la`: BOOLEAN a1 (bit 15), RANGE (0:7) a2 (14 to 12), RANGE (-8:7) a3 (11
to 8), BOOLEAN a4 (7), RANGE (0:15) a5 (6 to 3), RANGE (0:7) a6 (2 to 0). `lc` of PKN5: RANGE
(0:255) c1, c2 (the two bytes of word 0), RANGE (0:4095) c3 (word 1, bits 15 to 4), BOOLEAN c4
(3), RANGE (-4:3) c5 (2 to 0), INTEGER1 c6 and BYTE c7 (word 2), an enumeration of three c8
(word 3, bits 15 and 14), RANGE (0:65535) c9 (word 4), RANGE (-128:127) c10 (word 5, top
byte). `lc` of PKO1: c1, c2 as before, c3 (word 1, 15 to 4), BOOLEAN c4 (3), RANGE (0:1) c5
(2), RANGE (-1:0) c6 (1), BOOLEAN c7 (0).

### 3.1 The layout - built

- A packed record is filled one 16-bit word at a time, from the top bit down. The widths are
  the ND-500's with INTEGER 16 bits and INTEGER1 and BYTE 8; a component that does not fit
  starts the next word; INTEGER4 is two whole words; BYTES or a record inside starts on a
  word. The record of RM 12004 lies exactly as the manual draws it (PKL1).
- `BOOLEAN ARRAY PACKED`: one bit per element, element i is bit i MOD 16 counted from the
  top of the word i / 16, counted from the word element 0 would lie in; the array takes the
  words from the one that holds its lowest index to the one with its highest. Confirmed
  byte by byte with lowest indexes that are no multiple of 16 (PKM9): `pd(8:15)`, 2 bytes,
  with 8 and 15 set prints 0 129; `pe(5:20)`, 4 bytes, with 5, 16 and 20 set prints 4 0 136
  0; `pg(17:40)`, 4 bytes, with 17, 32 and 40 set prints 64 0 128 128. So `fe_bit_element`
  in `src/planc/fe/layout.inc` holds as it stood. A negative bound of such an array is
  `*** WARNING - NEGATIVE BOUND ILLEGAL`.
- Start values (PKN1, PKN2, PKN7): `ps(0:7) := (TRUE, FALSE, TRUE, TRUE, FALSE, FALSE, FALSE,
  TRUE)` is the word 130400B; `pj(3:12)` with ten values is 014510B - its first value is bit
  3 of the word; `pk(14:18)` is 000002B 160000B. A packed record takes a start value too:
  `la : va := (TRUE, 5, -3, FALSE, 9, 6)` is the one word 156516B.
- A range with a negative bound gets the same bits as on the ND-500 (PKN4, one record
  BOOLEAN, the range, BOOLEAN per range; the width read from the bytes printed with the
  last BOOLEAN set, and the lowest and highest value stored and read back):

  | range | bits | stored lowest, highest; read back |
  |---|---|---|
  | (-1:0) | 1 | -1, 0 |
  | (-1:1) | 1 | -1, **-1** |
  | (-3:3) | 2 | **1**, **-1** |
  | (-3:-2) | 2 | **1**, -2 |
  | (-1:2) | 3 | -1, 2 |
  | (-8:7) | 4 | -8, 7 |
  | (-129:127) | 8 | **127**, 127 |
  | (-100:128) | 9 | -100, 128 |

  The ranges printed bold lose values, exactly as on PLANC-500 G (`BUGS.md` A19: refused
  on both machines). (-1:2) and (-100:128), where the highest value has more binary digits
  than the size of the lowest, get the extra bit on the ND-100 too.

### 3.2 A component of some bits read - built

The pack word into A; shifted left until the component's top bit is bit 15 (nothing when it
is there); shifted right by 16 less the width, with zeros (`SHA ZIN SHR`) or with the sign
(`SHA SHR`) for a range with a negative bound and INTEGER1. A BOOLEAN is read the same way.

```
; va.a2 =: n   (PKM2)
534    46000 LDA ,X 0
535   154401 SHA 1
536   156463 SHA ZIN SHR 15
537     5132 STA I * 132
; va.a3 =: n   the sign   (PKM2)
555    46000 LDA ,X 0
556   154404 SHA 4
557   154464 SHA SHR 14
; va.a6 =: n   the lowest bits   (PKM2)
617    46000 LDA ,X 0
620   154415 SHA 15
621   156463 SHA ZIN SHR 15
; va.a1 =: f ; va.a4 =: f   (PKM3)
532    46000 LDA ,X 0
533   156461 SHA ZIN SHR 17
534     5067 STA I * 67
535    46000 LDA ,X 0
536   154410 SHA 10
537   156461 SHA ZIN SHR 17
540     5063 STA I * 63
; vc.c1 =: n   8 bits on a byte: shifts, no LBYT   (PKN5)
571    46000 LDA ,X 0
572   156470 SHA ZIN SHR 10
; vc.c6 =: n   INTEGER1, the top byte   (PKN5)
707    46002 LDA ,X 2
710   154470 SHA SHR 10
; vc.c8 =: e   an enumeration   (PKN5)
750    46003 LDA ,X 3
751   156462 SHA ZIN SHR 16
; r.a2   r a record parameter: its first word is "I ,B d", no X   (PKM5)
465    45606 LDA I ,B - 172
466   154401 SHA 1
467   156463 SHA ZIN SHR 15
; lr.a2   lr declared in the routine   (PKM5)
546    44610 LDA ,B - 170
547   154401 SHA 1
550   156463 SHA ZIN SHR 15
```

The word is loaded for every read - also straight behind a store into it and when A holds
it. `va.a2 + 1`, `n + va.a5` (the component first, then `ADD I n`) and `r.a2 + r.a3` (the
left side waits in a word of the stack element) follow the rules of any value that is
worked out (`emitter-patterns.md` PT 4).

### 3.3 A value stored into a component of some bits - built

More than one bit: the value in A; X := the record if it is not there; `SAD SHR width` (the
low bits of the value go to the top of D); A := the pack word; `SHA ROT` until the top bit of
the component is bit 15; `SAD width` (the old bits fall out of A, the new ones come in from
D); `SHA ROT` by the number of the component's lowest bit; the word is stored. The three
counts add up to 16. The constant 0 has no value and `SHA width` in place of `SAD width`.

```
; 5 =: va.a2   (PKM1)
501   170405 SAA 5
502    54164 LDX * 164
503   154675 SAD SHR 3
504    46000 LDA ,X 0
505   155401 SHA ROT 1
506   154603 SAD 3
507   155414 SHA ROT 14
510     6000 STA ,X 0
; n =: va.a6   the lowest bits: no second rotation   (PKM1)
527    45136 LDA I * 136
530   154675 SAD SHR 3
531    46000 LDA ,X 0
532   155415 SHA ROT 15
533   154603 SAD 3
534     6000 STA ,X 0
; 4000 =: vc.c3   from the top bit: no first rotation   (PKN5)
521    44157 LDA * 157
522    54155 LDX * 155
523   154664 SAD SHR 14
524    46001 LDA ,X 1
525   154614 SAD 14
526   155404 SHA ROT 4
527     6001 STA ,X 1
; 0 =: va.a2   (PKM1)
543    46000 LDA ,X 0
544   155401 SHA ROT 1
545   154403 SHA 3
546   155414 SHA ROT 14
547     6000 STA ,X 0
; v =: r.a2   r a record parameter   (PKM5)
503    44607 LDA ,B - 171
504   154675 SAD SHR 3
505    45606 LDA I ,B - 172
506   155401 SHA ROT 1
507   154603 SAD 3
510   155414 SHA ROT 14
511     5606 STA I ,B - 172
; v =: r.c3   its second word: X is loaded in front of SAD SHR   (PKO1)
471    44607 LDA ,B - 171
472    54606 LDX ,B - 172
473   154664 SAD SHR 14
474    46001 LDA ,X 1
475   154614 SAD 14
476   155404 SHA ROT 4
477     6001 STA ,X 1
; v =: lr.a2   lr declared in the routine   (PKM5)
524    44606 LDA ,B - 172
525   154675 SAD SHR 3
526    44610 LDA ,B - 170
527   155401 SHA ROT 1
530   154603 SAD 3
531   155414 SHA ROT 14
532     4610 STA ,B - 170
```

8 bits that are one byte of the word, any value but the constant 0: a byte store. T := the
address of the record, X := the number of the byte from the start of the record, `SBYT`. X
is then no longer the record, and the next component loads it again. The constant 0 goes
the way of the shifts.

```
; 1 =: vc.c1   (PKN5)
507   170401 SAA 1
510    54167 LDX * 167
511   146176 COPY SX DT
512   171400 SAX 0
513   142600 SBYT
; n =: vc.c7   the low byte of the third word   (PKN5)
546    45130 LDA I * 130
547    54130 LDX * 130
550   146176 COPY SX DT
551   171405 SAX 5
552   142600 SBYT
; 7 =: pp.c2   behind a pointer   (PKO1)
674   170407 SAA 7
675    55072 LDX I * 72
676   146176 COPY SX DT
677   171401 SAX 1
700   142600 SBYT
; v =: r.c2   r a record parameter: T from its word   (PKO1)
500    44607 LDA ,B - 171
501    50606 LDT ,B - 172
502   171401 SAX 1
503   142600 SBYT
; 0 =: vc.c1   (PKO1)
656    54101 LDX * 101
657    46000 LDA ,X 0
660   154410 SHA 10
661   155410 SHA ROT 10
662     6000 STA ,X 0
```

One bit. The constant 1 or TRUE: `SAA 1`, T := the pack word, `BSET ONE bit DT`, `STT`. The
constant 0 or FALSE: T := the word, `BSET ZRO bit DT`, `STT`, and nothing is loaded into A.
Anything else: the value in A, X := the record, `BLDA 0 DA` (the lowest bit of A into the
one-bit register K), T := the word, `BSTA bit DT`, `STT`.

```
; TRUE =: va.a1 ; FALSE =: va.a4   (PKM3)
502   170401 SAA 1
503    54117 LDX * 117
504    52000 LDT ,X 0
505   174376 BSET ONE 170 DT
506    12000 STT ,X 0
507    52000 LDT ,X 0
510   174076 BSET ZRO 70 DT
511    12000 STT ,X 0
; f =: va.a4   f is in A   (PKM3)
513   176605 BLDA 0 DA
514    52000 LDT ,X 0
515   176276 BSTA 70 DT
516    12000 STT ,X 0
; f =: vc.c4   X is loaded in front of BLDA   (PKO1)
570    54167 LDX * 167
571   176605 BLDA 0 DA
572    52001 LDT ,X 1
573   176236 BSTA 30 DT
574    12001 STT ,X 1
; 1 =: vc.c5   a RANGE (0:1) is stored like a BOOLEAN   (PKO1)
603   170401 SAA 1
604    54153 LDX * 153
605    52001 LDT ,X 1
606   174226 BSET ONE 20 DT
607    12001 STT ,X 1
; -1 =: vc.c6   another constant goes the long way   (PKO1)
630   170777 SAA - 1
631    54126 LDX * 126
632   176605 BLDA 0 DA
633    52001 LDT ,X 1
634   176216 BSTA 10 DT
635    12001 STT ,X 1
; TRUE =: r.a4   r a record parameter   (PKM5)
512   170401 SAA 1
513    51606 LDT I ,B - 172
514   174276 BSET ONE 70 DT
515    11606 STT I ,B - 172
; TRUE =: lr.a1   lr declared in the routine   (PKM5)
533   170401 SAA 1
534    50610 LDT ,B - 170
535   174376 BSET ONE 170 DT
536    10610 STT ,B - 170
```

`n > 3 =: va.a1` is the relation as a value (1.2) and then `BLDA 0 DA ; LDT ,X 0 ; BSTA 170 DT
; STT ,X 0` (PKM3).

**TRUE is remembered in A** (PKO3). Behind `TRUE =: a component of one bit` the next TRUE has
no `SAA 1`; stored into a bit it goes the way of "anything else", stored into a BOOLEAN
data-element it is the plain `STA I`. It is TRUE that is remembered, not the number 1 (`1
=: n` behind it loads again), it is kept over a FALSE stored in between, and it is NOT
known behind the `BLDA` way (the third TRUE in a row has `SAA 1` again).

```
; TRUE =: va.a1 ; TRUE =: va.a4 ; TRUE =: vb.a1 ; TRUE =: f   (PKO3)
503   170401 SAA 1
504    54156 LDX * 156
505    52000 LDT ,X 0
506   174376 BSET ONE 170 DT
507    12000 STT ,X 0
510   176605 BLDA 0 DA
511    52000 LDT ,X 0
512   176276 BSTA 70 DT
513    12000 STT ,X 0
514   170401 SAA 1
515    54146 LDX * 146
516    52000 LDT ,X 0
517   174376 BSET ONE 170 DT
520    12000 STT ,X 0
521     5143 STA I * 143
; TRUE =: va.a1 ; 1 =: n   (PKO3)
522   170401 SAA 1
523    54137 LDX * 137
524    52000 LDT ,X 0
525   174376 BSET ONE 170 DT
526    12000 STT ,X 0
527   170401 SAA 1
530     5135 STA I * 135
```

### 3.4 A BOOLEAN component as a condition - built

The pack word into A, a skip on the bit, the jump: `BSKP ONE bit DA` in front of the jump
that is made when the condition does NOT hold, `BSKP ZRO` when it is turned round by NOT.
A jump of more than 127 words is the same skip and `JMP I`. No list of address words is
written between the skip and its jump (PKM5: the list stands in front of the `BSKP`).

```
; IF va.a1 THEN   (PKM4)
523    46000 LDA ,X 0
524   175375 BSKP ONE 170 DA
525   124003 JMP * 3
; IF NOT va.a4 THEN   (PKM4)
545    46000 LDA ,X 0
546   175075 BSKP ZRO 70 DA
547   124003 JMP * 3
; IF va.a1 AND va.a4 THEN ... ELSE   the word is loaded twice   (PKM4)
637    46000 LDA ,X 0
640   175375 BSKP ONE 170 DA
641   124007 JMP * 7
642    46000 LDA ,X 0
643   175275 BSKP ONE 70 DA
644   124004 JMP * 4
; IF va.a1 THEN <more than 127 words>   (PKN6)
556    46000 LDA ,X 0
557   175375 BSKP ONE 170 DA
560   125121 JMP I * 121
; IF NOT va.a4 THEN <more than 127 words>   (PKN6)
1024   46000 LDA ,X 0
1025  175075 BSKP ZRO 70 DA
1026  125166 JMP I * 166
; IF vb.a4 THEN   a list was due: it stands in front of the skip   (PKM5)
1013  175275 BSKP ONE 70 DA
1014  124014 JMP * 14
```

Every other component in a condition stands in a relation and is read as a value:

```
; IF va.a2 = 5   (PKM4)
567    46000 LDA ,X 0
570   154401 SHA 1
571   156463 SHA ZIN SHR 15
572   171005 SAT 5
573   140065 SKP DA EQL ST
574   124003 JMP * 3
; IF va.a3 < 0   (PKM4)
614    46000 LDA ,X 0
615   154404 SHA 4
616   154464 SHA SHR 14
617   130003 JAP * 3
```

### 3.5 An element of a row of bits: the address and the number of the bit - built

The index goes into A: a constant or a data-element as any value (nothing when A is known
to hold it), "data-element + or - a constant" through X (`LDX ; AAX ; COPY SX DA`),
anything else worked out in A. Then `SAD ZIN SHR 4` leaves the index / 16 in A and the index
MOD 16 in the top four bits of D; `LDX` loads the address of the word element 0 lies in (a
word of a list; `LDX ,B d`, the first word of the descriptor, for a parameter); `RADD SA DX`
makes X the address of the element's word; `SHD ZIN SHR 14` brings the index MOD 16 down.
The ND-100 has no instruction that takes the number of a bit from a register, so PLANC-100 F
makes the instruction in T and runs it with `EXR ST`: to read, `LDT *` a word that holds `SHA
0` and `RADD SD DT` - the shift that brings the element to the top bit; to store, `SHD 3 ;
LDT *` a word that holds `BSTA 170 DA` (or `BSET ZRO 170 DA`) and `RSUB SD DT`. Each such
word is a number of the list, and every use has a word of its own.

Three of these shifts are written with a seventh bit in the count, where the same
instructions elsewhere have six: `SAD ZIN SHR 4` is 156774B, `SHD ZIN SHR 14` 156364B, and
the `SHA ZIN SHR 17` behind `EXR` 156561B (156461B behind a component, 3.2).

### 3.6 An element of a row of bits read - built

```
; pa(3) =: f   (PKM7)
536   170403 SAA 3
537   156774 SAD ZIN SHR 4
540    54131 LDX * 131
541   146057 RADD SA DX
542   156364 SHD ZIN SHR 14
543    50132 LDT * 132
544   146016 RADD SD DT
545    46000 LDA ,X 0
546   140660 EXR ST
547   156561 SHA ZIN SHR 17
550     5126 STA I * 126
; pa(i + 2) =: f   the index through X   (PKM7)
612    55062 LDX I * 62
613   173402 AAX 2
614   146175 COPY SX DA
615   156774 SAD ZIN SHR 4
; pa(i * 2) =: f   (PKO2)
601    45107 LDA I * 107
602   154401 SHA 1
603   156774 SAD ZIN SHR 4
; IF a(k) THEN 1 RETURN ENDIF   a a parameter   (PKM8)
466    44611 LDA ,B - 167
467   156774 SAD ZIN SHR 4
470    54606 LDX ,B - 172
471   146057 RADD SA DX
472   156364 SHD ZIN SHR 14
473    50013 LDT * 13
474   146016 RADD SD DT
475    46000 LDA ,X 0
476   140660 EXR ST
477   156561 SHA ZIN SHR 17
500   131003 JAZ * 3
; IF NOT pa(4) THEN   (PKM7)
757   140660 EXR ST
760   156561 SHA ZIN SHR 17
761   131403 JAF * 3
```

As a condition it is the value and the jump on A of any BOOLEAN place (1.5).

### 3.7 A value stored into an element of a row of bits - built for the measured orders

The value goes into K (`BLDA 0 DA`), the index into A, and the instruction that is run is
`BSTA bit DA`; the word is stored. FALSE loads nothing and runs `BSET ZRO bit DA`. TRUE is
always `SAA 1 ; BLDA 0 DA` here.

```
; TRUE =: pa(3)   (PKM6)
502   170401 SAA 1
503   176605 BLDA 0 DA
504   170403 SAA 3
505   156774 SAD ZIN SHR 4
506    54164 LDX * 164
507   146057 RADD SA DX
510   156364 SHD ZIN SHR 14
511   154203 SHD 3
512    50161 LDT * 161
513   146616 RSUB SD DT
514    46000 LDA ,X 0
515   140660 EXR ST
516     6000 STA ,X 0
; FALSE =: pa(8)   (PKM6)
533     6000 STA ,X 0
534   170410 SAA 10
535   156774 SAD ZIN SHR 4
536    54134 LDX * 134
537   146057 RADD SA DX
540   156364 SHD ZIN SHR 14
541   154203 SHD 3
542    50133 LDT * 133
543   146616 RSUB SD DT
544    46000 LDA ,X 0
545   140660 EXR ST
546     6000 STA ,X 0
```

The order of value and index:

```
; TRUE =: pa(i)   a plain index: the value, then the index   (PKM6)
566   170401 SAA 1
567   176605 BLDA 0 DA
570    45107 LDA I * 107
571   156774 SAD ZIN SHR 4
; f =: pa(i)   f is in A   (PKM6)
617     5063 STA I * 63
620   176605 BLDA 0 DA
621    45056 LDA I * 56
622   156774 SAD ZIN SHR 4
; FALSE =: a(k + 1)   a a parameter   (PKM8)
530    54611 LDX ,B - 167
531   173401 AAX 1
532   146175 COPY SX DA
533   156774 SAD ZIN SHR 4
534    54606 LDX ,B - 172
; f =: pa(i + 1)   f is in A: the index in X first, and A is still known   (PKO2)
614     5077 STA I * 77
615    55073 LDX I * 73
616   173401 AAX 1
617   176605 BLDA 0 DA
620   146175 COPY SX DA
; TRUE =: pa(i * 2)   the index waits in a word of the stack element   (PKM6)
662    45015 LDA I * 15
663   154401 SHA 1
664     4606 STA ,B - 172
665   170401 SAA 1
666   176605 BLDA 0 DA
667    44606 LDA ,B - 172
; f =: pa(i * 2)   (PKO2)
647    45041 LDA I * 41
650   154401 SHA 1
651     4606 STA ,B - 172
652    45041 LDA I * 41
653   176605 BLDA 0 DA
654    44606 LDA ,B - 172
; FALSE =: pa(i * 2)   (PKO2)
632     6000 STA ,X 0
633    45055 LDA I * 55
634   154401 SHA 1
635   156774 SAD ZIN SHR 4
; i > 4 =: pa(i + 2)   the value, the index in X, K, and A is saved in a word that is never read   (PKM6)
642   170400 SAA 0
643    55034 LDX I * 34
644   173402 AAX 2
645   176605 BLDA 0 DA
646     4606 STA ,B - 172
647   146175 COPY SX DA
650   156774 SAD ZIN SHR 4
; i > 3 =: pa(i)   (PKO2)
734   170400 SAA 0
735   176605 BLDA 0 DA
736     4606 STA ,B - 172
737    45351 LDA I * - 27
740   156774 SAD ZIN SHR 4
```

The words of the list the stores of PKM6 run (one per statement, 673 to 704):

```
673   176375 BSTA 170 DA
674   176375 BSTA 170 DA
675   174175 BSET ZRO 170 DA
676   176375 BSTA 170 DA
```

A whole row of bits as an argument is the descriptor of any array (2.4) with the address of
the word of index 0:

```
; pb as an argument, pb(1:16)   (PKM8)
664   170420 SAA 20
665   146151 COPY SA DD
666   170401 SAA 1
667    50131 LDT * 131
670    54602 LDX ,B - 176
671    32006 STF ,X 6
; pa as an argument, pa(0:31)   (PKM8)
636   170437 SAA 37
637   144151 SWAP CLD SA DD
640    50151 LDT * 151
641    54602 LDX ,B - 176
642    32006 STF ,X 6
```

### 3.8 INTEGER1 ARRAY PACKED - built as BYTES

(PKN3; `BUGS.md` A20.) PLANC-100 F lays it out and reaches it exactly as BYTES: `SIZE` is 6
for (1:4), 4 for (0:3), 4 for (2:5), 2 for (3:3), and an element is `SBYT` / `LBYT`. `LBYT`
gives 0 to 255, so -2 stored into an element reads back as 254 and `pe(4) < 0` does not hold
- the manual gives INTEGER1 -128 to 127. Ours copies the real compiler on the ND-100 (owner
2026-12-04; `fe_int1_packed_bytes` in `src/planc/fe/layout.inc`, the element read in `lower.c`
without its sign); `BYTES : xe(0:5) = pe` lies over the array's whole words, xe(0) the unused
byte in front of pe(1). The ND-500 (PLANC-500 G, `tests/oracle/be/PKI02`) and the host read
the element with its sign, as the manual says. PKN3 is in the `must` list of `e2e_nd100`.

```
; -2 =: pe(4)   (PKN3)
567   170776 SAA - 2
570   171404 SAX 4
571    50124 LDT * 124
572   142600 SBYT
; pe(4) =: n   (PKN3)
625   171404 SAX 4
626    50067 LDT * 67
627   142200 LBYT
630     5067 STA I * 67
```

### 3.9 The forms of PKP1, one probe each - built 2026-12-11

(`BUGS.md` A21.) PKP1 mixed four forms in one program; each now has a probe of its own,
measured on PLANC-100 F, and all six (PKR1 to PKR6) and PKP1 are the real object and program
file (`e2e_nd100`, list `must`).

**A row of bits declared in a routine** (PKR6; `packed_local_bits` in `src/planc/fe/packed.inc`).
One word among the locals, filled on entry with the address of the word index 0 lies in,
the words of the row behind the waiting values - as any array declared in a routine (2.6);
the elements are then reached with `LDX ,B d` like those of a parameter. Built for a lowest
index 0 only (the only one measured).

```
462   146135 COPY SB DA
463   172400 AAA 0
464     4610 STA ,B - 170
465    44606 LDA ,B - 172
466   156774 SAD ZIN SHR 4
467    54610 LDX ,B - 170
```

**A component of 8 bits on a byte of a record declared in a routine, stored into** (PKR1;
`pk_field_store`): T := B + the displacement of the word the byte lies in, X := 0 for the
high byte and 1 for the low one. Measured over three words.

```
; v =: lr.b1 ; v + 1 =: lr.b2 ; ... ; v + 5 =: lr.b6   (PKR1)
463   146136 COPY SB DT
464   173211 AAT - 167
465   171400 SAX 0
466   142600 SBYT
...
473   171401 SAX 1          ; lr.b2, the same word
500   173212 AAT - 166      ; lr.b3, the next word
522   173213 AAT - 165      ; lr.b6
523   171401 SAX 1
```

**A bit as an operand of AND / OR as a value** (PKR2, PKR3; `pk_andor`). A bit and a
BOOLEAN data-element: the bit, then `AND I f`. The data-element first and a component: f
into A, X := the record, A saved (`STA ,B -172`), the component, `AND ,B -172`. Two
elements: the left side is stored into TWO words in a row, only the first is read.

```
; f AND vc.c4 =: g   (PKR2)
527    45072 LDA I * 72
530    54072 LDX * 72
531     4606 STA ,B - 172
532    46000 LDA ,X 0
533   154410 SHA 10
534   156461 SHA ZIN SHR 17
535    70606 AND ,B - 172
; pa(3) AND pa(i) =: f   (PKR3)
545   140660 EXR ST
546   156561 SHA ZIN SHR 17
547     4606 STA ,B - 172
550     4607 STA ,B - 171
...                         ; pa(i)
563    70606 AND ,B - 172
```

**An element stored into an element with an index through X**, `pa(i) =: pa(i + 1)` (PKR4;
`pk_elem_copy`): the index into X first, then the element read, X saved with `STX` just in
front of the `LDX` that takes it; `BLDA 0 DA`, a `STA` into a word that is never read, the
index back into A and the store.

```
517    55142 LDX I * 142
520   173401 AAX 1
521    45140 LDA I * 140
522   156774 SAD ZIN SHR 4
523    14606 STX ,B - 172
524    54136 LDX * 136
...                         ; the rest of the read of pa(i)
533   156561 SHA ZIN SHR 17
534   176605 BLDA 0 DA
535     4607 STA ,B - 171
536    44606 LDA ,B - 172
537   156774 SAD ZIN SHR 4  ; the store as for an index in A
```

**A relation stored into an element with a constant or a worked-out index** (PKR5;
`pk_elem_store`). A constant index: the relation, `BLDA 0 DA ; STA ,B t`, then the index (as
for an index that is a data-element). A worked-out index:

```
; n > 3 =: pa(i * 2)   (PKR5)
556    45112 LDA I * 112
557   171003 SAT 3
560   143056 SKP DT LST SA
561   124003 JMP * 3
562   170401 SAA 1
563   124002 JMP * 2
564   170400 SAA 0
565     4606 STA ,B - 172
566    45101 LDA I * 101
567   154401 SHA 1
570     4607 STA ,B - 171
571    44606 LDA ,B - 172
572   176605 BLDA 0 DA
573    44607 LDA ,B - 171
574   156774 SAD ZIN SHR 4
```

### 3.10 Not measured - each refused by name

Any other use than a read and a plain store (ADDR, `++`, `:=:`, a WRITE parameter, the
variable of a FOR); a store used as a value; a call in the value stored into a component; a
component of some bits in an array of records or in the record a routine returns; an index
that is an array element, a record component or a call; `OUTPUT` straight of a bit (store
it into a BOOLEAN first). From the forms above: a row in a routine with a lowest index other
than 0 or a start value; AND / OR between a BOOLEAN and an element, between a component and
an element or another component, or with a component of a record that is not of the module;
an element stored into an element where the index of either is anything else than in PKR4,
or the row is a parameter, in a routine or in a record; a relation stored into an element is
built only for the plain relations of 3.7. A row in a record with a negative lowest index
(measured, PKQI, no sure rule yet: `docs/measurements/bit-rows-2026-12-10.md` section 6).

## 4. Records, pointers, arrays of other elements, two dimensions

These have a document of their own, written the same way: `docs/be-nd100/record-patterns.md`
(probes DR1 to DR7, DM1, DF1; the code is `src/planc/be-nd100/emit100_rec.inc`). What is said in
2.6 and 2.7 above about arrays inside a routine and BYTES with an odd lowest index still
stands: measured, not built (`BUGS.md` nd100 D13).

## 5. Layout measured in round thirteen: sets, pointers to arrays, REAL arrays (probes LY1 to LY5)

Method: a marker word with a start value in front of and behind the data-element under test;
the words between them in the real object are its size. `src/planc/fe/layout.inc` has the numbers;
all five probes are the real object (`e2e_nd100`, list `must`) and only DECLARE the
data-elements, so these are sizes, not code.

| data-element | words | probe |
|---|---|---|
| a set of 1 to 16 members (an enumeration of 3, `(0:0)`, `(0:15)`) | 1 | LY1 |
| 17 to 32 members (`(0:16)`, `(0:31)`) | 2 | LY1 |
| 33 to 64 members (`(0:32)`, `(0:40)`, `(0:47)`, `(0:63)`) | 4 | LY1, LY5 |
| 65 to 128 members (`(0:64)`, `(0:79)`, `(0:95)`, `(0:96)`, `(0:100)`) | 8 | LY1, LY5 |
| 129 to 256 members (`(0:128)`, `(0:199)`) | 16 | LY5 |
| `INTEGER ARRAY POINTER`, `BYTES POINTER`, `INTEGER4 ARRAY POINTER`, `INTEGER2 ARRAY POINTER` | 3 | LY2 |
| `INTEGER POINTER` | 1 | LY2 |
| `REAL ARRAY ra(0:2)` | 9 (3 a REAL) | LY3 |
| `REAL8 ARRAY rb(0:2)` | 12 (4 a REAL8) | LY3 |
| `REAL`, `REAL8` | 3, 4 | LY3 |
| `RECORD` with `REAL` and `INTEGER`; with an array pointer and `INTEGER` | 4, 4 | LY4 |
| `RECORD PACKED` of an INTEGER, a BOOLEAN and an `INTEGER RANGE (0:7)` | 2 | LY4 |
| `RECORD PACKED` of two BOOLEANs | 1 | LY4 |
| `RECORD PACKED` of INTEGER1, INTEGER, INTEGER1 | 3 | LY4 |
| `pr ARRAY (1:3)` of the first, and of the third, `ARRAY PACKED` | 6, 9 | LY4 |

The bits of a set are rounded up to a power of two of at least 16, NOT to whole words of 32
members; the ND-500 rounds up to a power of two of bytes as well (probe SQ27: 65 to 96
members are 16 bytes there too). Only the SIZE is
built for sets: every operation on one is still refused for the ND-100 (`set_word` is 0 in
the row). An array of array pointers was not measured.
