# The start of an inner block: set constant and declaration, PLANC-100 F and PLANC-500 G

Measured 2026-10-18 with `tools/oracle/run-probes100.sh` (PLANC-100 F, `tests/oracle100-fe/FIB*`) and
`tools/oracle/run-probes.sh` (PLANC-500 G, `tests/oracle/dcl/FB02` to `FB14`; the same sources). Each probe
has its real `.diag` and, when it ran, `.out` beside it. Built in `parse_statements` (`src/fe/parse.c`).
Open part: `BUGS.md` B4.

## 1. A set constant first in an inner block (PLANC-100 F)

`FIB01` (the source of `tests/oracle/dcl/FB01`: a set constant first in a handler, behind `THEN`, `ELSE`,
`DO`, `WHILE`, `FOR .. DO`, `INCASE` and the `ELSE` of a CASE) compiles with 0 diagnostics on PLANC-100 F
and the program prints 2, as on PLANC-500 G. Ours kept the old rule for target 100 only; it gave
`EXPECTS ":" ILLEGAL SYNTAX "("`. Now both targets use one rule: "type name, then (" is a declaration only
at the start of a routine body or the main program.

## 2. A declaration first in an inner block

| Probe | Block | Real messages (F and G the same, except as noted) |
|---|---|---|
| FIB02 | `THEN` | 12 `":"`, 13 store operator `"T"`, 14 `"T"` |
| FIB03 | `ELSE` | the same three |
| FIB04 | `DO` | the same three |
| FIB05 | `FOR .. DO` | the same three |
| FIB06, FIB07 | `ELSE` / `INCASE` of a CASE | the same three (FIB07 on PLANC-100 F also gives three times `REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS` at line 16; G does not, `FB07`) |
| FIB08 | after a statement | 13 `":"`, 14 store operator `"T"` |
| FIB09 | after `WHILE` in a DO | the same three |
| FIB10 | handler | the same three |
| FIB11 | after a set constant | 13 `":"` only |
| FIB12 | two declarations | `":"` on both lines, then the cascade of t and u |
| FIB14 | `INTEGER : t := 5` | 12 `":"`, 13 `"T"` |

Position does not matter: the line is read as it is after a statement. Ours read a declaration and compiled
it; now the declaration path is closed for the start of an inner block (not for `TYPE` and `CONSTANT`: not
measured). All of these match word for word (`diag_text.messages_match_planc100_for_the_commands` and the
`oracle` list).

## 3. Not built: ARRAY, POINTER, REAL behind the type word

`FIB13`, `FIB15` to `FIB31`: the table in `BUGS.md` B4. Ours gives the first message only. The rule that
makes the second message is not derivable from these probes (stop rule); it needs the expression parse of the
real compiler (not verified, not read).
