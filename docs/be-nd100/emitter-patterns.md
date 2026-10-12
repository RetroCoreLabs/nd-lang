# The instruction sequences the ND-100 back end writes, and where each was read

`src/be-nd100/emit100.c` cites this file as "PT n". Every line marked **listing** is copied
from a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the object the real
PLANC-100 F wrote for `tests/oracle100/NAME.PLNC` (run `tools/oracle/run-probes100.sh` on the
probe; the file is `oracle-out/nd100/NAME/NAME.CODE`). Addresses and words are octal; the
listing's addresses are one higher than load addresses (`brf-decoded.md` section 5). `a`, `b`,
`c` are INTEGER data-elements of the module. Measured 2026-10-12.

What the real compiler does and this back end does not is in section 10.

## 1. Data

All data-elements of the module stand first, in the order of their declarations, in the same
area as the code (`code-patterns.md` section 1; `GEN01`, `HELLO`). The sizes are the ND-100
row of `src/fe/layout.inc`.

## 2. Reaching a data-element: an address word

Listing, N100A, `7 =: a` and `b - a =: c`:

```
500  170407 SAA 7
501    5167 STA I * 167        -> 670
522   45150 LDA I * 150        -> 672
523   65145 SUB I * 145        -> 670
524    5147 STA I * 147        -> 673
670  2 LR  456                 the address of a
672  2 LR  457                 the address of b
673  2 LR  460                 the address of c
```

Ours: `lda i Lp3` ... `Lp3: .word Lv1`.

## 3. The main program

Listing, HELLO:

```
464  11 AFL 10                 eight zero words in front of the program
474  14 MAIN MAIN
474  171400 SAX 0
475  135024 JPL I * 24         -> REF 5INIT
476       0                    frame words the program uses (AFR at the end: 0; N100A: 1)
477  2 LR 1                    the address of the INISTACK array
500     455                    its length in words
501       0
502       0
...
520  135006 JPL I * 6          -> REF 5QUIT: the program ends
```

## 4. Arithmetic on 16-bit values

Listing, N100A and N100D (the statement is given first):

```
a + 5 =: c             LDA I a ; AAA 5 ; STA I c                        172405
b - 5 =: c             LDA I b ; AAA - 5 ; STA I c                      172773
a + 127 / a - 128      AAA 177 / AAA - 200
a + 128 =: c           LDA I a ; ADD * n     (n -> the word 200)
a - 129 =: c           LDA I a ; SUB * n     (n -> the word 201)
b - a =: c             LDA I b ; SUB I a ; STA I c
a * b =: c             LDA I a ; MPY I b ; STA I c
a * 9 =: c             LDA I a ; MPY * n     (n -> the word 11)
a * 2, * 4, * 8        SHA 1, SHA 2, SHA 3                              154401..3
b / a =: c             LDA I b ; SAD SHR 20 ; LDT I a ; RDIV ST ; STA I c
b / 9 =: c             LDA I b ; SAD SHR 20 ; SAT 11 ; RDIV ST
b / -7 =: c            ... SAT - 7 ; RDIV ST                            171371
- a =: c               LDA I a ; COPY CM2 SA DA ; STA I c               146755
7, -5, 127, -128       SAA 7, SAA - 5, SAA 177, SAA - 200
300, -1000, 128, -129  LDA * n               (n -> a word with the number)
a + b * 2 - 5          LDA I b ; SHA 1 ; ADD I a ; AAA - 5
a * (b - 1)            (b in A) AAA - 1 ; MPY I a
(a + b) * (b - a)      LDA I a ; ADD I b ; STA ,B - 172 ; LDA I b ; SUB I a ; MPY ,B - 172
(a + 1) + (b - 2)      ... STA ,B - 172 ; LDA I b ; AAA - 2 ; ADD ,B - 172
a - (b - 5)            (b - 5) STA ,B - 172 ; LDA I a ; SUB ,B - 172
b / (a - 9)            LDA I a ; AAA - 11 ; STA ,B - 172 ; LDA I b ; SAD SHR 20 ;
                       LDT ,B - 172 ; RDIV ST
```

A value that has to wait goes into the frame from `B - 172` on; two values waiting at the
same time use `-172` and `-171` (N100D, the third statement), and a word is used again when
it is free.

## 5. After a library call: the error exit

Every call of a library routine with two exits is followed by `JPL I` to `5ERET`
(`code-patterns.md` section 4; HELLO 516-517).

## 6. A 16-bit value made 32 bits: `SAD SHR 20`

Word 154760. It shifts A,D sixteen places right with the sign: A goes into D, A is filled
with its sign. Used before every division (section 4) and to hand a number to `5UTI4`
(section 8). nd100-as writes `sad shr 16` as 154660 (`design.md` section 4.3); the back end
writes `.word 0154760`.

## 7. Conditions

Listing, N100B. The skip instruction skips the jump when the condition HOLDS:

```
IF a = 7        LDA I a ; SAT 7 ; SKP DA EQL ST ; JMP * n            140065
IF a >< 7       ... SKP DA UEQ ST ; JMP                              142065
IF a < b        LDA I a ; LDT I b ; SKP DA LST ST ; JMP              143065
IF a > b        ... SKP DT LST SA ; JMP                              143056
IF a <= 7       ... SAT 7 ; SKP DT GRE SA ; JMP                      141056
IF a >= b       ... SKP DA GRE ST ; JMP                              141065
b >= 300        LDA I b ; LDT * n ; SKP DA GRE ST    (n -> the word 454)
a + 1 = b - 292 LDA I a ; AAA 1 ; STA ,B - 172 ; LDA I b ; SUB * n ; COPY SA DT ;
                LDA ,B - 172 ; SKP DA EQL ST ; JMP
WHILE FALSE     JMP
```

A loop (N100C): the condition at its place, `JMP` out, and `JMP` back at ENDDO.

## 8. OUTPUT

Listing, N100A, `OUTPUT(1,'I8',c)`, and HELLO, `OUTPUT(1,'A12',msg)`:

```
506  170401 SAA 1              the device
507   54602 LDX ,B - 176       X := FREES, where the new stack element will be
510    6006 STA ,X 6           first parameter
511  170401 SAA 1              the highest index of the format text 'I8'
512  144151 SWAP CLD SA DD     into D; A := 0, the lowest index
513   50161 LDT * 161          the address of the text
514   32007 STF ,X 7           T, A, D: three words at X+7
515   45156 LDA I * 156        c
516  154760 SAD SHR 20         two words
517   22012 STD ,X 12          at X+10, X+11
520  135155 JPL I * 155        -> REF 5UTI4
521  135155 JPL I * 155        -> REF 5ERET

512  170413 SAA 13             HELLO: the highest index of msg(0:11)
513  144151 SWAP CLD SA DD
514   50007 LDT * 7            the address of msg
515   32012 STF ,X 12          three words at X+10
516  135006 JPL I * 6          -> REF 5UTBY
517  135006 JPL I * 6          -> REF 5ERET
```

A constant number (N100B, `OUTPUT(1,'I4',1)`): `LDD * n ; STD ,X 12` with the two words
`0, 1` at n. A text is two characters to a word, the first in the high byte, a zero byte to
fill (`'A12'` = 40461 31000); each use of a literal has its own copy.

## 9. Address words in the middle, and far jumps

Listing, N100A: the main program is longer than an instruction reaches (127 words), so the
address words are written in the middle with a jump round them:

```
666  124020 JMP * 20
667  20 REF 5INIT
670  2 LR 456
...
```

Listing, N100D, an IF whose THEN part is longer than 127 words, and a long loop:

```
1267  125046 JMP I * 46        to the ELSE part, through an address word
2343  125012 JMP I * 12        back to the start of the loop
```

## 10. Where the real compiler's code differs from ours (BUGS.md nd100 D1)

The instructions above are the ones this back end writes. The real compiler writes fewer of
them, because it remembers what is in its registers:

- A value still in A is not loaded again: `300 =: b` then `a + b =: c` is
  `LDA * n ; STA I b ; ADD I a ; STA I c` (N100A 502-505).
- X is loaded with FREES once and used again while nothing changed it: an OUTPUT that
  follows code which left FREES in X starts `SAA 1 ; STA ,X 6` with no `LDX ,B - 176`
  (BE02 620-621, after the `LDX` at 615).
- A comparison with 0 has forms of its own: `JAN`, `JAP`, `JAZ`, `JAF`, `SKP LST SA`,
  `SKP GRE SA` (N100B 1152-1215).
- An address word is used again by later instructions while it is in reach, and the
  place where the words are written in the middle is chosen by a rule not worked out yet
  (it can stand inside a statement: N100A 1104).

So a program that needs any of these is the same in what it does and prints, and different
in its bytes. `HELLO` needs none of them and is byte for byte the real program.
