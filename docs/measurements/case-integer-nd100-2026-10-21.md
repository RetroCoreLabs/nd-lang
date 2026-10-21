# CASE on an INTEGER selector and on a constant, PLANC-100 F (E11, D41 rest)

Measured 2026-10-21 on the real PLANC-100 F, the real BRF-LINKER C01 and the real PLANC-1BANK
library under nd100x (`tools/oracle/run-probes100.sh`). Evidence is the code the linker lists for the
object the real compiler wrote (`LIST-BRF-CODE`), the messages, and what the program prints.
Probes in `tests/oracle100`: `CW6`, `CW7`, `CX1` to `CX9`, `CY1` to `CYT`, `CZ1` to `CZM`, `CU1` to
`CUF`, `CV1` to `CV8`, `ES3` (each has `NAME.PLNC`, `NAME.diag`, `NAME.out`; the real object and
program file are in `tests/nd100-golden`). Built from this: `src/fe/lower.c` (`case_int_kind`),
`src/fe/parse.c` (`case_worked_out_100`, `case_constant_in_byte_100`), `src/be-nd100/emit100_case.inc`.
The rules are written in `docs/be-nd100/case-patterns.md` sections 5 and 6.

## 1. How the object was read

The earlier note said the object "is not run". The cause is the oracle script: PLANC-100 F gives the
warning `OUT OF RANGE`, writes the BRF, and the script does not link a unit that had a diagnostic.
The BRF is there. `run-probes100.sh` on the `.BRF` (the script accepts a BRF as a source) links it
with the real linker and runs it. Every probe printed the value the program should print (the
selector picks the group the manual says), so the objects are good programs and not traps.

## 2. What the object is

Selector in A, then (CX1: `n`, an INTEGER; A already holds it, so no load):

```
LDT * (255)              the word 377 in the list
SKP DT GRE SA            T >= A, signed
JMP else
JAN else                 SKP DA GRE + JMP made short: A negative goes to else
COPY SA DX
LDX ,X I * table
JMP ,X 0
```

and, for a value that cannot be negative (CW6: `k + 1`, k a range from 0 up to 3), after `STA ,B -172`:

```
LDT * (255) ; SKP DT MGRE SA ; JMP else ; SKP DA MGRE ; JMP else ; COPY SA DX ; ...
```

The table has 256 words in both. A plain data-element or parameter is loaded and not stored (CX1,
CYH, CZI); everything else (an expression, a component, an element, a call) is stored into a new
word of the frame first (section 4 of case-patterns.md).

## 3. Which form: the table of probes

| Selector | Form | Probes |
|---|---|---|
| `n`, `n` INTEGER; INTEGER2; a parameter | signed | CX1, CX6, CYH, CZI |
| `n + 1`, `n * 2`, `n / 2`, `n - 1`, `n AND 3`, `n MOD 4`, `n MOD 8`, `- n`, `n + m`, `(n + 1) * 2`, `n MOD 4 + 1` | signed | CX2, CX4, CX5, CX8, CX9, CYA to CYD, CYR, CYS |
| an array element, a call, a call plus 1 | signed | CYL, CYQ, CYP |
| `k + 1`, `1 + k`, `k * 2`, `k + k`, `k / 2`, `k MOD 2`, `k AND 1`, `k OR 1`, `k * k`, `k + k + k`, `k * 100`, `k + 300` (k a range from 0 or 1) | by magnitude | CW6, CY2, CY3, CY4, CY8, CY9, CZ3, CZ4, CZ6, CZ7, CZF, CZG, CZA, CYN |
| `k + (0 - 1)` | by magnitude (the value is -1) | CZ5 |
| `k - 1`, `k - k`, `- k`, `k + n`, `n + k`, `k - 1 + 1`, `tw - 1` | signed | CY1, CZ2, CY5, CY6, CY7, CZC, CZB |
| `k - 0` | by magnitude, no subtraction written | CZ1 (not built) |
| a range `(-2:2)` or `(-100:100)`, plain or `+ 1` | signed | CZ9, CZH, CZ8 |

The rule built: signed when the expression has a plain INTEGER leaf, a range with a bound below
0, or a minus (binary with a right operand other than 0, or unary). A constant leaf does not change
it. Not signed otherwise, with `+ * / MOD AND OR`.

## 4. Labels

Labels outside 0 to 255 are not in the table (CYF 300, CYG -1): the group is written and no entry
names it. Label 255 is the last entry (CYM). `INCASE 1, 2` has one group and two entries.
Without ELSE the real compiler stops with 254 errors `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN
INCASE PARTS` for a CASE of three labels (CX3): no object.

## 5. A constant selector

| Value | Code in front of `LDX ,X I * table ; JMP ,X 0` | Warning | Probes |
|---|---|---|---|
| 0 to 127 | `SAX n` | OUT OF RANGE | CV1, CV2, CV6, CV7, CV8, CU1, CU2, CUA, CX7, CYT, ES3 |
| 128 to 255 | `LDX * (word)` | none | CU3 to CU6, CV3, CUC to CUF |
| -128 to -1 | `JMP else ; SAX n` | OUT OF RANGE | CV5, CU7 |
| below -128, above 255 | `JMP else ; LDX * (word)` | OUT OF RANGE | CV4, CU8, CU9, CUB |

`100 + 100` and the name of a CONSTANT (200) are the same as the value (CUC, CUD). `INCASE 255` and
`INCASE 128:255` match (CUE, CUF).

## 6. Odd things

Written in `docs/real-compiler-faults.md` 2.37: the warning on the plainest CASE, the 256-word table,
`k + (0 - 1)` compared by magnitude, `k - 0` without a subtraction, no warning from 128 to 255 and the
dead code behind `JMP else`.

## 7. Compared

`e2e_nd100`: 78 new probes in `must_object` (designed 360 to 438, unit 215 of 215, 538 of 538 loaded) (object and program file equal to the real ones; run
under nd100x). Not built, refused by name: `k - 0` (CZ1), `ABS`, `SHIFT`, `XOR`, `**`, INTEGER1,
INTEGER4 and BYTE inside the selector, a range type from 2 up as a plain selector.
