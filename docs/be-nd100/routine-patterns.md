# Routines, parameters, locals and calls on the ND-100: what PLANC-100 F writes

`src/be-nd100/emit100_routines.inc` and the frame comment in `src/fe/lower.c` cite this
file. Every listing line is copied from a `NAME.CODE` file: the real BRF-LINKER's
`LIST-BRF-CODE` of the object the real PLANC-100 F wrote for `tests/oracle100/NAME.PLNC`
(`tools/oracle/run-probes100.sh` on the probe; the file is
`oracle-out/nd100/NAME/NAME.CODE`). Addresses and words are octal; listing addresses are
one higher than load addresses. Measured 2026-10-12 on probes BE01, BE02, BE04, N100E,
N100F, N100G, N100H.

## 1. The stack element

The B register points 200B words past the start of the element (RM 12199-12208). Word `w`
of the element is `B - 200B + w`.

| word | B offset | what |
|---|---|---|
| 0 | -200 | LINK |
| 1 | -177 | PREVB |
| 2 | -176 | FREES: where the next stack element will start |
| 3 | -175 | EOS |
| 4 | -174 | SYS |
| 5 | -173 | ERRCODE |
| 6.. | -172.. | the parameters, in the order written, one word each |
| then | | ONE word for the in-value and/or the out-value, if the routine has either |
| then | | the locals, in the order declared |
| then | | words for values that wait while something else is worked out |

Evidence, from BE01 (the word behind the call of `5ENTR` is filled in by an `AFR` group
after the routine):

| routine | heading | count word | where things are |
|---|---|---|---|
| `r0` | no parameters | 0 | |
| `r1(p)` | | 1 | p -172 |
| `r3(p,q,r)` | | 4 | p, q, r -172, -171, -170; a waiting value -167 |
| `sub(p,q)` | out-value | 3 | p, q -172, -171; the value word -170 is never touched |
| `twice` | in-value, out-value | 1 | the in-value is stored at -172 on entry |
| `addto(p)` | in-value, out-value, local x | 3 | p -172, in-value -171, x -170 |
| `fact(n)` | out-value | 2 | n -172 |
| `loc(p)` | out-value, locals x, y, z | 5 | p -172, x -170, y -167, z -166 |

So a routine with an out-value and no in-value still has the value word, and nothing is
ever stored there: the out-value travels in A. The main program has no parameters; its
locals start at -172 (BE02: `m`), and its count word is the first of the five words behind
the call of `5INIT`.

`INTEGER1`, `INTEGER2` and `BYTE` parameters and values are one word like `INTEGER`
(BE03).

## 2. Entry and exit

```
460  146547 COPY AD1 SL DX      the entry point                         BE01 r0
461  135006 JPL I * 6           -> REF 5ENTR
462       0                     the count word (AFR 0,462)
...
466  135003 JPL I * 3           -> REF 5LEAV: ENDROUTINE and RETURN

537    4606 STA ,B - 172        a routine with an in-value starts with this    BE01 twice
527   44606 LDA ,B - 172        "p - q RETURN": the out-value in A              BE01 sub
530   64607 SUB ,B - 171
531  135002 JPL I * 2           -> REF 5LEAV
526  170411 SAA 11              "9 ERRETURN": the error value in A              N100F
527  135005 JPL I * 5           -> REF 5ERET
```

`ENDROUTINE` gets its `JPL I (5LEAV` only when control can come there: `sub` ends with the
`JPL` of its RETURN. N100E, `IF a > b THEN a RETURN ELSE b RETURN ENDIF` as the last
statement of `pick`:

```
563  143056 SKP DT LST SA
564  124003 JMP * 3             to the ELSE part
565  135005 JPL I * 5           a RETURN
566  124003 JMP * 3             the jump round the ELSE part: written, never run, and it
567   44607 LDA ,B - 171          points at 571, the first address word
570  135002 JPL I * 2           b RETURN
571  20 REF 5ENTR               no JPL for ENDROUTINE
```

The order in the object: the data, then the routines in the order of the source (each:
code, its address words, its texts), then eight zero words, then the main program.

## 3. A call

```
566   44606 LDA ,B - 172        n                                        BE01 fact
567  172777 AAA - 1
570   54602 LDX ,B - 176        X := FREES
571    6006 STA ,X 6            first parameter: word 6 of the new element
572  134363 JPL * - 15          the routine calls ITSELF: straight to its entry
573  135005 JPL I * 5           -> REF 5ERET
574  120606 MPY ,B - 172        the out-value is in A
```

- A routine other than the caller itself is always called through an address word, however
  near it is: `JPL I * 31` -> `LR 470` (BE02 535). A routine that calls itself from more
  than 128 words behind its entry does so too: `JPL I * 4` -> `LR 614` (N100E 1047).
- The second and third parameter follow with no new `LDX`: `STA ,X 7`, `STA ,X 10`
  (BE01 674-702).
- The constant 0 as an argument is `STZ ,X 6` with nothing loaded; `LDX` comes first then
  (BE04 532-533, N100E 1662-1666).
- The word after every call is `JPL I (5ERET`. The callee's normal exit skips it; its error
  exit runs it (RM 12268).

### 3.1 The in-value

A constant or a data-element is loaded last, after the arguments; anything else is
worked out first and waits in a word of the frame while arguments are written:

```
1020  SAA 6 ; LDX ,B -176 ; STA ,X 6 ; SAA 5 ; JPL I addto        5 addto(6)        BE01
1122  LDA I h ; AAA 1 ; LDX ; STA ,X 6 ; LDA I g ; JPL I inv       g inv(h + 1)      N100E
1171  LDA n ; AAA 1 ; STA ,B -170 ; LDA n ; LDX ; STA ,X 6 ;
      LDA ,B -170 ; JPL I inv                                     (n + 1) inv(n)    N100E
 624  LDA I g ; AAA 1 ; JPL I iw                                  (g + 1) iw(k), k WRITE   N100H
```

### 3.2 WRITE and READ WRITE parameters

The callee stores into its own parameter word. The caller writes nothing for a WRITE
parameter before the call, writes the value for READ WRITE, and copies back afterwards:

```
613  JPL I rw ; JPL I 5ERET ; LDX ,B -176 ; LDA ,X 6 ; STA I g          rw(g)             BE02
660  SAA 3 ; LDX ; STA ,X 6 ; LDA I h ; STA ,X 10 ; JPL I mix ; JPL I 5ERET ;
     LDX ,B -176 ; LDA ,X 7 ; STA I g ; LDA ,X 10 ; STA I h              mix(3, g, h)      BE02
723  JPL I both ; JPL I 5ERET ; STA ,B -171 ; LDX ; LDA ,X 6 ; STA I g ;
     LDA ,B -171 ; STA I h                                               both(g) =: h      BE02
544  JPL I both ; JPL I 5ERET ; STA ,B -171 ; LDX ; LDA ,X 6 ; STA I g   both(g) alone     N100H
```

The out-value goes into a word of the frame before the copy-back even when the call is a
statement of its own; it is then not loaded again.

### 3.3 A call inside an argument

The new stack element is filled in place at FREES. A call inside the second or a later
argument would fill its own element at the same place, so FREES is moved past the words
in front of that argument and moved back after the inner call:

```
1530  SAA 1 ; LDX ,B -176 ; STA ,X 6             three(1, one(1), n)      N100E
1533  COPY SX DA ; AAA 7 ; STA ,B -176           FREES := X + 7
1536  SAA 1 ; LDX ,B -176 ; STA ,X 6 ; JPL I one ; JPL I 5ERET
1543  STA ,B -170                                the out-value waits
1544  LDA ,B -176 ; AAA -7 ; STA ,B -176         FREES back
1547  LDA ,B -170 ; LDX ,B -176 ; STA ,X 7
1552  LDA ,B -171 ; STA ,X 10 ; JPL I three ; JPL I 5ERET
```

- The number is the X index of the argument the inner call stands in: 7, 10 (N100E 1607),
  12 for the number of `OUTPUT` (BE01 754-756).
- For the first argument nothing is moved (N100H 1060-1074, `one(one(one(1)))`).
- With nothing written yet - the argument follows WRITE parameters only - X was never
  loaded and FREES is read from the frame: `LDA ,B -176 ; AAA 7 ; STA ,B -176` (N100H
  565-567).
- When X still holds FREES after the inner call, because a WRITE parameter was copied back
  through it, the move back is `COPY SX DA ; AAA -12 ; STA ,B -176` (N100F 1141-1143).
- The move back stands straight after the inner call, before the rest of the argument:
  `three(1, one(3) + 1, 2)` has `AAA 1` after it (N100E 1644-1653).

## 4. Calls among the operands of an operator

```
h - fact(3)          call ; STA ,B t ; LDA I h ; SUB ,B t                      BE01 1327
9 - one(3)           call ; STA ,B t ; SAA 11 ; SUB ,B t                       N100H 1004
40 / one(3)          call ; STA ,B t ; SAA 50 ; SAD SHR 20 ; LDT ,B t ; RDIV   N100H 1031
n * fact(n-1)        call ; MPY ,B n                                           BE01 566
one(p) + one(2)      call ; STA ,B t ; call ; ADD ,B t                         N100E 474
fact(3) - fact(4)    call ; STA ,B t1 ; call ; STA ,B t2 ; LDA ,B t1 ; SUB ,B t2   BE01 1354
(g + 1) - (h - 2)    LDA I g ; AAA 1 ; STA ,B t1 ; LDA I h ; AAA -2 ; STA ,B t2 ;
                     LDA ,B t1 ; SUB ,B t2                                     N100E 1404
(h + 1) / (n - 1)    ... STA ,B t1 ; ... STA ,B t2 ; LDA ,B t1 ; SAD SHR 20 ;
                     LDT ,B t2 ; RDIV ST                                       N100E 1431
IF one(3) > n        call ; LDT ,B n ; SKP DT LST SA ; JMP                     N100E 1460
IF n > one(3)        call ; COPY SA DT ; LDA ,B n ; SKP DT LST SA ; JMP        N100E 1472
IF 3 > one(3)        call ; COPY SA DT ; SAA 3 ; SKP DT LST SA ; JMP           N100H 665
```

So `-` and `/` with two sides that both need working out take two frame words, left side
first; that holds without calls too.

## 5. Storing 0

```
1074   1170 STZ I * 170         0 =: g       (a data-element of the module)    N100E
1075    606 STZ ,B - 172        0 =: m       (a local)
 727   1007 STZ I * 7           0 =: g =: h                                    N100H
 730   1013 STZ I * 13
 621 170400 SAA 0               0 RETURN                                       N100E
```

## 6. IF without ELSE has no jump at its end

```
462   44606 LDA ,B - 172        IF p = 0 THEN RETURN ENDIF                      BE04
463  131402 JAF * 2
464  135003 JPL I * 3           RETURN
465  135003 JPL I * 3           the next statement (p ERRETURN)
```

PLANC-500 G does the same (`docs/be-nd500/code-patterns.md` 6.1).

## 7. FOR over a range (probe N100I)

```
526    1170 STZ I * 170         0 =: s                       FOR i IN 1:10 DO s + i =: s ENDFOR
527  170401 SAA 1
530    5167 STA I * 167         the start value into i
531   45165 LDA I * 165         the body
532   61165 ADD I * 165
533    5163 STA I * 163
534   55163 LDX I * 163         X := i
535  146575 COPY AD1 SX DA      A := X + 1
536    5161 STA I * 161         i := A
537  171012 SAT 12              the limit
540  140067 SKP DX EQL ST       the value i HAD is the limit: out
541  124370 JMP * - 10          else once more
```

- The test is for EQUAL, on the old value; after a loop that ran to its end the variable
  is one past the limit (the probe prints 11).
- `REVERSE`: `LDX I i ; COPY SX DA ; AAA -1 ; STA I i ; SAT 1 ; SKP DX EQL ST ; JMP`
  (1011-1017).
- Bounds that are not both constants: a test in front, `LDT I n ; SKP DT GRE SA ; JMP past`
  (577-601; with REVERSE `SAT 2 ; SKP DA GRE ST`, 1053-1055).
- A limit that is a data-element is read again at every round (`LDT I n` at 577 and 610).
  A limit that is an expression is worked out ONCE into a frame word - AFTER the start
  value is stored (732-737, `FOR i IN n:n+3`: `STA I i ; LDA I n ; AAA 3 ; STA ,B -172 ;
  COPY SA DT ; LDA I i ; SKP DT GRE SA`). PLANC-500 G works the limit out first.
- A local as the control variable: the same with `,B` (464-502).
- There is no jump after the loop when it has no EXITWHILE group.
- `FOR i IN 3:1` with constant bounds is the warning `FOR-ENDFOR LOOP WITH MAXIMUM 1
  ITERATION`, and a probe with a warning is not loaded.

## 8. Relations and division without sign (probe N100J)

One operand that is an enumeration, a BYTE or an INTEGER RANGE that is never negative
makes the relation one "without sign": the same code with `MLST` for `LST` and `MGRE` for
`GRE`.

```
u1 > u2    two (0:255)       LDA I u1 ; LDT I u2 ; SKP DT MLST SA ; JMP      143456   516-521
v1 > 100   v1 (0:65535)      LDA I v1 ; SAT 144 ; SKP DT MLST SA                      562-564
v1 < 40000                   LDA I v1 ; LDT * n ; SKP DA MLST ST             143465   604-606
w < u1     w INTEGER = -5    LDA I w ; LDT I u1 ; SKP DA MLST ST   (does not hold)    626-631
c1 > green an enumeration    ... SAT 1 ; SKP DT MLST SA                               720-721
b1 >= u1   BYTE              ... LDT I u1 ; SKP DA MGRE ST                   141465   743-744
v1 / 7                       LDA I v1 ; SWAP CLD SA DD ; SAT 7 ; RDIV ST     8571    1014-1017
u1 / u2                      LDA I u1 ; SWAP CLD SA DD ; LDT I u2 ; RDIV ST          1035-1040
v1 / v2    two (0:65535)     both made two words with SWAP CLD SA DD, the divisor at X+6,
                             the dividend in A,D, a call of the library, COPY SD DA   764-777
```

The last one is not built: the back end refuses 32-bit arithmetic.

## 9. Where ours differs (BUGS.md nd100 D1)

The sequences above are what `emit100_routines.inc` writes. The real compiler leaves out
loads of values it knows to be in A or X from the statement before (`@` straight after
entry: BE01 537-540 has no `LDA ,B -172`; an `OUTPUT` after a copy-back has no `LDX`: BE02
620), uses `JAF` and its relatives for a comparison with 0, and places its address words
by a rule of its own. Probe N100G needs none of that and is the real object word for word.
