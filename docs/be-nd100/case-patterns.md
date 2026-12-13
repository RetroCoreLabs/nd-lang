# CASE on the ND-100: one jump through a table

Measured on PLANC-100 F (round ten, 2026-10-12). Every listing line below is a line of the
linker's `LIST-BRF-CODE` of the probe named (`tests/oracle100/CSA` to `CSF`); the real object
and program file of each probe are in `tests/nd100-golden` and the probes are on the `must`
list of `e2e_nd100`. Code: `src/planc/be-nd100/emit100_case.inc`; the front end makes the table
statement in `lower_case` (`src/planc/fe/lower.c`).

## 1. What PLANC-100 F writes

PLANC-100 F never compares value by value. A `CASE` whose selector is a range or an
enumeration is one jump through a table.

A selector that is a RANGE (CSA 462-473, CSB 463-473):

```
LDA ,B sel            the selector in A (no load when A holds it already, CSA 462-463)
SAT 17                T := the highest value the type holds, a power of two less one;
                      LDT * (a word with 255) when that is above 127
SKP DT MGRE SA        T >= A, magnitude (so a negative selector is "large")
JMP else              to the ELSE group
SKP DA MGRE           A >= 0, magnitude: always true, written all the same
JMP else
COPY SA DX            X := A
LDX ,X I * table      X := the entry: a word of the list holds the address of the table
JMP ,X 0
```

A selector that is an ENUMERATION (CSC 464-466): `LDX ,B sel ; LDX ,X I * table ; JMP ,X 0`.
Nothing is compared.

Each group is code as ever, ending with `JMP end`; the ELSE group comes last and falls out
at the end.

## 2. The table

* **One word per value the TYPE has.** It is not cut to the highest value used. A range takes
  the bits its highest value needs, at least one: `(0:255)` and `(0:128)` are 256 words (the
  limit is `LDT *`), `(0:100)` is 128 (`SAT 177`), `(0:8)` and `(1:9)` are 16 (`SAT 17`),
  `(0:5)` and `(1:5)` are 8, `(0:2)` and `(1:2)` are 4, `(0:1)` and `(0:0)` are 2 (`SAT 1`).
  An enumeration has one word per member (CSC: 4).
* A word holds the address of the group of that value, or of the ELSE group (CSA: 256
  words, entry 2 is the group of 2, entry 5 the group of 5, the rest the ELSE group).
* The table lies **behind the texts of the CASE**, where the ENDCASE is: CSD has the texts
  of the first CASE (735-756), its table (757), the texts of the second CASE (1357 on) and
  its table. For a routine without texts it lies behind the list words (CSA 511).
* The word of the list that holds the address of the table is a word like any other
  (CSA 506-507: `AFR 511,507` fills it). A second CASE has its own `LF 377`, as every
  other constant that is not within reach of an earlier one (CSD 671 and 705).

## 3. What is measured and what is refused

Measured: the selector a local, a parameter, a data-element of the module; with an ELSE
group; groups with one value, a list of values and a range of values (`INCASE 2:4`, `INCASE
7, 9`: CSB); an enumeration parameter (CSC). Refused by the front end with its own message
(`BUGS.md` nd100 D41): a selector that has to be worked out (a table needs a place), a
constant selector (the real compiler gives `OUT OF RANGE` and no object: ES3), a CASE over a
range without an ELSE group (the real compiler wants one or all values: BE09 line 56), a
selector of 32 bits, a value outside the type.

Round twelve (ES1, ES2, real object and program file): a CASE over an ENUMERATION with a group
for every value needs no ELSE, and an enumeration data-element of the module is a selector.

```
LDX ,B sel ; LDX ,X I * table ; JMP ,X 0       a parameter or local (ES2 462-464)
STA I c ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0   a data-element of the module that A holds (ES1 500-503)
```

Every group ends with `JMP end`, the last one too (`JMP * 1` at ES2 475), and nothing leads to
the ELSE label: behind the ENDCASE A is known when all groups left the same thing in it (ES2:
`r RETURN` is `JPL I (5LEAV` with no `LDA`).

A range that starts above 1, `(2:5)`, gives the warning `OUT OF RANGE` in PLANC-100 F as in
PLANC-500 G, and a probe with a warning is not run (CSF first had two).

## 4. A selector that is worked out (round fourteen; probes CW1 to CWD, E11)

When the selector is not a data-element or a parameter - a component of a record, an element of
an array, the value of a call, a value behind a pointer - PLANC-100 F works it out into A and
stores it into a NEW word of the stack element, which nothing reads again. The jump follows
with the value still in A (the front end makes the word, `lower_case`, and the back end places
it like the word of a handler or of a limit, `on_take`):

```
CW4  rc(2) a range:   ... JPL I (call) ; STA ,B -172 ; SAT 3 ; SKP DT MGRE SA ; JMP else ;
                      SKP DA MGRE ; JMP else ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0
CW2  ea(i) an enum:   LDX I i ; LDA ,X I * ea ; STA ,B -172 ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0
CW1  r1.c an enum:    LDX * ; LDA ,X 1 ; STA ,B -172 ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0
```

- The word is never given back in the routine: the second CASE of CW2 stores into -171, and the
  expression `(g + 1) * (h + 2)` behind a CASE (CWB) has its waiting word behind it.
- A CASE inside a group of a CASE, and a CASE in a FOR, take one word each (CWC, CWD).
- A record component is worked out the same way (CW1, CW9), a value behind a pointer too (CW8),
  an element of an array parameter too (CWA).
- An expression of type INTEGER - `k + 1`, `n MOD 4` - is no range: section 5.

## 5. A selector of type INTEGER (round fifteen; probes CW6, CW7, CX1 to CX9, CY1 to CYT, CZ1 to CZM)

PLANC-100 F gives the warning `OUT OF RANGE` at the CASE and writes the object. It runs: the
oracle script stops after a warning, so the object has to be loaded from the BRF
(`tools/oracle/run-probes100.sh NAME.BRF`). Applies to a plain INTEGER or INTEGER2 (a data-element,
a parameter, a component, an element, a value of a routine of the program) and to every expression
made of them. The selector is worked out as in section 4 (a plain data-element or parameter is
loaded and not stored; everything else is stored into a new word of the frame), then:

```
CX1  n (INTEGER):   LDT * (255) ; SKP DT GRE SA ; JMP else ; JAN else ; COPY SA DX ;
                    LDX ,X I * table ; JMP ,X 0
CW6  k + 1 (k a range from 0):  ... STA ,B -172 ; LDT * (255) ; SKP DT MGRE SA ; JMP else ;
                    SKP DA MGRE ; JMP else ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0
```

- The limit is always `LDT * 255`, never `SAT`. The table has 256 words whatever the labels are.
- Two forms. **Signed** (GRE and `JAN`, the short jump of `SKP DA GRE`): the value can be negative.
  **By magnitude** (MGRE, as a range): it cannot. Signed when one of these is in the tree: a plain
  INTEGER or INTEGER2, a range with a bound below 0, a `-` (also unary) whose right operand is not
  the constant 0 (`k - 1`, `k - k`, `- k`). Not signed: ranges from 0 or 1 combined with `+ * / MOD
  AND OR` and constants (`k + 1`, `k * 2`, `k + k`, `k / 2`, `k MOD 2`, `k AND 1`, `k OR 1`, `k * 100`,
  `k + 300`, `1 + k`), also `k + (0 - 1)` (CZ5). A range from 1 (`tw + 1`) is the same as from 0.
- Operations: `AAA n`, `SHA 1` for `* 2`, `RADD SA DA`, `ADD`, `MPY`, `AND`, `ORA`, `COPY CM2 SA DA` for
  `- k`, `RSUB SA DA`, `SAD SHR 20 ; SAT n ; RDIV ST ; COPY SD DA` for MOD and `/` (the code of the
  expression alone, copied from the existing rules).
- Labels outside 0 to 255 have their group written and no table entry (CYF 300, CYG -1). The
  highest entry (255) works (CYM). A group of an INCASE that has two values shares the label.
- A range `(-2:2)` or `(-100:100)` as a plain selector is signed too (CZ9, CZH). A range with a
  bound above 255 or from 2 up is not measured: refused.
- A negative selector or one above 255 goes to the ELSE group (the two jumps of the compare).
- Not measured, refused by name: INTEGER1, INTEGER4, `k - 0`, `ABS`, `SHIFT`, `XOR`, `**`, BYTE.

## 6. A constant selector

```
CV1  CASE 0:    ... STA I * ; SAX 0 ; LDX ,X I * table ; JMP ,X 0         (also 1, 2, 3, 4, 7, 100, 127)
CU3  CASE 128:  ... STA I * ; LDX * (word with the value) ; LDX ,X I * table ; JMP ,X 0   (128 to 255)
CV4  CASE 256:  ... JMP else ; LDX * (256) ; LDX ,X I * table ; JMP ,X 0
CV5  CASE -1:   ... JMP else ; SAX -1 ; LDX ,X I * table ; JMP ,X 0
```

- No compare, no load of A. `SAX` takes -128 to 127; the other values come from a word of the
  list by `LDX *`. A value outside 0 to 255 is a `JMP` to the ELSE group with the whole sequence
  written behind it (CV4, CV5, CU7 to CU9, CUB).
- Warning: `OUT OF RANGE` for 0 to 127 and for every value outside 0 to 255; none for 128 to 255.
  The value may be written `100 + 100` or by the name of a CONSTANT (CUC, CUD, CV7).
- ES3 (`CASE 2`) is such a selector: it has an object and runs (prints 2).
