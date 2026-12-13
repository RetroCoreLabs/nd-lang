# Routines, parameters, locals and calls on the ND-100: what PLANC-100 F writes

`src/planc/be-nd100/emit100_routines.inc` and the frame comment in `src/planc/fe/lower.c` cite this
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

## 10. A routine inside a routine (round thirteen; probes NA1 to NAP, tests/oracle100)

Every listing line is from the real PLANC-100 F object (`NAME.CODE`), addresses octal. Ours
is the real object word for word for all 19 probes (`NA1` to `NAC`, `NAD`, `NAE`, `NAG`,
`NAM`, `NAN`, `NAO`, `NAP`; `e2e_nd100`, list `must`).

The inner routine is a LOCAL SUBROUTINE with no stack element and no `5ENTR`. It stands IN
FRONT OF the routine round it, in the order of the source, and in front of the eight zero
words when it is declared inside the main program. Its parameters, its value word and its
locals are words of the OUTER routine's frame, laid out in the order of the source (NA2:
`n` -172, the outer value word -171, the return word -170, `a` -167, `b` -166, the inner
value word -165, count word 6).

```
NA2  outer(n) with inner(a, b) : a - b RETURN ; inner(n, 2) RETURN
460   146147 COPY SL DX         entry: X := the return address
461    14610 STX ,B - 170       kept in a word of the frame
462    44611 LDA ,B - 167       a
463    64612 SUB ,B - 166       b
464    54610 LDX ,B - 170       the end, and RETURN: the value in A
465   126001 JMP ,X 1           one past the word behind the call (JPL I (5ERET)
466   146547 COPY AD1 SL DX     the outer routine
467   135011 JPL I * 11         5ENTR
470        0 STZ *              the count word, 6
471    44606 LDA ,B - 172       n
472     4611 STA ,B - 167       the argument into the parameter word of the inner routine
473   170402 SAA 2
474     4612 STA ,B - 166
475   135004 JPL I * 4          JPL I inner
476   135004 JPL I * 4          JPL I (5ERET
477   135004 JPL I * 4          JPL I (5LEAV
```

- A call: the arguments are written with `STA ,B d` (`STZ ,B d` for the constant 0), not
  through X; the in-value last (NA9: `LDA ,B -172 ; JPL I inner`); a WRITE parameter is
  copied back with `LDA ,B p ; STA place` (NA3: `LDA ,B -166 ; STA ,B -170`). The call is
  always through an address word; `JPL I (5ERET` stands behind it. The FREES that moves
  while an argument that is a call stands behind a first one is moved for the inner
  routine too (NAB: `COPY SX DA ; AAA 7 ; STA ,B -176` round `inner(n + 1)` in the second
  argument of an ordinary routine).
- The end of the inner routine is written only when control can come there (NAA: no
  second `LDX ,B t ; JMP ,X 1` behind `0 RETURN`).
- The inner routine has its own list of address words and constants behind it (NA6: `STZ
  * 3` behind the second inner routine); the words of the CALLS are in the outer routine's
  list at its end, in the order of first use.
- A call, an `OUTPUT` or any library call inside the inner routine is followed by `JMP I
  ,B t` in place of `JPL I (5ERET`: an error leaves the inner routine and the outer one and
  goes on up (NAD 477, NAN 475).
- THE WORDS THAT WAIT ARE NOT GIVEN BACK. NAE: the inner `(m + 1) * (m - 1)` waits in -165,
  the outer `(n + 2) * inner(n + 3)` in -164, count word 7. NAP, two inner routines that
  both need one: the first waits in -165, the SECOND ROUTINE's own words start behind it
  (return word -164, parameter -163, value word -162, waiting word -161), count 13B.
  So the real compiler lays the frame out as it compiles, and every offset the front end
  gave to something declared behind an inner routine moves up by the waiting words that
  routine used. Ours does the same (`em->shift` in `emit100.c`, `frame_peek`; the front end
  gives each inner routine's `frame_size` for it).
- A routine that calls ITSELF from inside the inner routine is wrong in PLANC-100 F: the
  return address lives in one word, a second call writes over it, and the probe (`m +
  inner(m - 1)`) never ended. Nothing is built for it and the probe is not on a list.
- Round fourteen (probes NR1 to NR3, NR5 to NR9; `docs/measurements/pointer-calls-nd100-2026-10-19.md`
  section 2): an array or BYTES argument of an inner routine is `... LDT * ; STF ,B d` into the frame
  of the outer routine; an INTEGER4 argument is `STD ,B d`; an INTEGER4 out-value is in A,D; the
  inner routine may call the outer one (`JPL I` through the address word, then `JMP I ,B t`).
- Not measured, refused by name: a handler, a FOR over a list or a local array in a routine
  that has an inner routine; ERRETURN and `MONITOR_CALL` inside the inner routine; a text, a
  32-bit WRITE parameter or a 32-bit in-value of the inner routine.
- A routine inside a routine inside a routine (NR4, built 2026-11-29): the innermost code comes
  first (474, return word -171), then the middle one (504, return word -172), then the outer
  one (513). The middle one calls the innermost with `JPL I inner ; JMP I ,B -172`, and the
  word of that call is in the list behind the middle one (512).

## 11. A call through a routine pointer (probes NP1 to NP8)

```
NP1  ADDR setg =: rp ; IND(rp)(42)
534   44026 LDA * 26            ADDR setg: the word with the entry address
535    5026 STA I * 26          rp
536  170452 SAA 52
537   54602 LDX ,B - 176
540    6006 STA ,X 6            the parameters as for any routine
541   55022 LDX I * 22          X := rp
542  136000 JPL ,X 0            the call
543  135021 JPL I * 21          JPL I (5ERET
NP3  IND(vp)  (no parameter list)   LDX I * 25 ; JPL ,X 0 ; JPL I (5ERET
```

Built for a routine without an out-value (NP1, NP3, NP8: the real object). **PLANC-100 F
writes wrong code where the VALUE of such a call is used** (BUGS.md nd100 D44): `IND(fp)(21)
=: g` prints 21 (the manual: 42), `IND(fp)(21) + 1 =: g` 22 (43), `IND(fp)(h) =: g` with h = 4
prints 4 (8), the same call in a routine's expression 4 (7). The call is made after the
statement, with whatever A holds, and the store takes the ARGUMENT. NP6, where the call is
an argument of another pointer call, gave the right 10. Ours refuses the value of a call
through a pointer by that name.

A pointer that is a local or a parameter is loaded with `LDX ,B d` in place of `LDX I rp`, the rest is the same
(NQ1 to NQ7). The in-value of a call through a pointer is never loaded by the real compiler (`(5) IND(mp)`, NQA;
`real-compiler-faults.md` 1.28).

## 12. INISTACK in a routine that is not the main program (probes NI1 to NI4)

`5INIT` in place of `5ENTR`, and behind the count word the same four words the main program
has: the address of the array, its length in words, two zeros. The parameters and the value
word were written by the caller into the element that `5INIT` leaves behind; they are
copied from there, an in-value (which is in A at the entry) waits in word 4 of the head:

```
NI3  ROUTINE INTEGER,INTEGER (INTEGER, INTEGER) : sub(a, b) with a local and INISTACK stk2
624  146547 COPY AD1 SL DX
625  135026 JPL I * 26          5INIT
626       0 STZ *               count word 4
627       2 LR 456              stk2
630     145 STZ * 145           101 words
631       0                     0
632       0                     0
633    4604 STA ,B - 174        the in-value
634   54601 LDX ,B - 177        PREVB: the caller's element
635   56202 LDX ,X - 176        its FREES: where the caller wrote
636   46006 LDA ,X 6 ; 637 STA ,B - 172     a
640   46007 LDA ,X 7 ; 641 STA ,B - 171     b
642   46010 LDA ,X 10 ; 643 STA ,B - 170    the value word (junk)
644   44604 LDA ,B - 174 ; 645 STA ,B - 170 the in-value into its word
```

With no parameter and no value word nothing is copied (NI1). The caller is an ordinary one.
The words copied are `param_bytes / 2`. The array must be an INTEGER ARRAY of the module that
starts at 0 (the same as for the main program); an array declared in the routine is the
error `INVALID ARRAY FOR INISTACK INVOCATION "OWN"` in PLANC-100 F and PLANC-500 G alike
(probe EN2 and `tests/oracle/dcl/INI10`), which ours gives now (`check_inistack` in
`src/planc/fe/parse.c`).

## 13. STANDARD routines (probes NS1 to NSZ): built

`ROUTINE STANDARD` passes every argument as an ADDRESS, and the callee reads and writes
through it (`call_standard` and `emit_routine` in `emit100_routines.inc`;
`docs/measurements/standard-routines-nd100-2026-10-19.md`).

The callee: `COPY SL DX` (not `COPY AD1 SL DX`: the caller leaves no word behind the call),
`JPL I 5ENTR`, a parameter is `LDA I ,B -172`, a WRITE parameter `STA I ,B -171` (NS1
457-465); an out-value is in A as always (NS2 `LDA I ,B -172 ; SHA 1 ; JPL I (5LEAV`). A
record parameter is the address in one word, `LDX ,B -172 ; STA ,X 1` (NSL); an array
parameter is one word too, `SAX 1 ; LDA ,X I ,B -172` (NSA).

The caller (NS1, `st(5, g)`):

```
507  SAA 5               a constant or a worked-out value first goes into a word of the frame
510  STA ,B - 172
511  COPY SB DA          its address
512  AAA - 172
513  LDX ,B - 176
514  STA ,X 6
515  LDA * 25            the address of g: the word with it
516  STA ,X 7
517  LDA ,B - 176        FREES + 6 ...
520  AAA 6
521  SAT 2               ... the number of parameters in T
522  LDX * 21            the entry of the routine
523  JPL I * 21          JPL I 5CALL - and NO word behind it
```

What an argument is (each one an address in word 6 + k of the new element):

| Argument | Code | Probe |
|---|---|---|
| a constant, or a value worked out (`g + 4`, `dbl(4)`) | value into A, `STA ,B t`, then `COPY SB DA ; AAA t` | NS1, NS2, NS6, NS7 |
| a data-element of the module | `LDA *` (the word with its address) | NS1 |
| a local, a parameter | `COPY SB DA ; AAA d` | NS4, NS5 |
| a parameter of a STANDARD routine passed on | `LDA ,B d` (the address is in the word) | NS9 |
| an element of an array of the module, constant index | `LDA *` (address for index 0) `; AAA c` | NS8 |
| the same, index a data-element or a local | `LDA * ; ADD I i` (`ADD ,B d`) | NS8, NSR |
| the same, index `i + c` | `LDX I i ; AAX c ; LDA * ; RADD SX DA` (`COPY SA DX` when A holds i) | NS8, NSZ |
| a component of a record of the module | `LDA * ; AAA n` | NSC |
| a whole record | `LDA *`, the address of the record | NSL, NSQ |
| INTEGER4, INTEGER2, BOOLEAN | the address of the first word, like INTEGER | NSB, NSI, NSJ, NSW |
| a whole array or BYTES | the three words of the descriptor, `SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X k` (as for any routine); the next argument is stored over the second of them (2.26) | NSA, NSK, NSM, NSN |
| an array parameter passed on | `LDF ,B d ; LDX ,B -176 ; STF ,X k` | NSO |

- The words of a value that waits stay taken until the whole call is done. In `st(sf(3), g)`
  the 3 waits in -172 and the value of `sf(3)` in -171 (NSH); `st3(1, sf(g), h)` has the 1
  in -172 and the value of `sf(g)` in -171, and that word IS the argument: `STA ,B -171 ;
  LDA ,B -176 ; AAA -7 ; STA ,B -176 ; COPY SB DA ; AAA -171` (NSY).
- A STANDARD call inside a later argument of an ordinary call moves FREES like any call,
  the value waiting in a word meanwhile (NSX).
- The out-value is in A after the `5CALL`; `sv + 1 =: h` is `JPL I 5CALL ; AAA 1 ; STA I h`
  (NSD).

Refused by name: an in-value, a handler in force, a call inside a routine inside a routine,
a pointer call to a STANDARD routine, INISTACK in a STANDARD routine, a part of an array
(`ia(2:4)`), an index worked out in another way than the ones above.
