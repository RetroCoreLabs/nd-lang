# Known defects

Each entry names a real difference between this compiler and the specification or the real
PLANC-500 G compiler. An entry stays here until its cause is found and fixed. Tests that are
affected name the entry.

## B1 - What the real compiler drops after a malformed token is not understood

**Seen in:** message comparison for probes LEX02-05, LEX16, LEX25, LEX26, LEX31, LEX39, LEX47,
PRE01, PRE02, PRE04 (`tests/oracle/TEXT-OPEN`).

**What is right today:** the `ILLEGAL CHARACTER` message itself, its line, and that no second
message is given for the same token.

**What is wrong:** the messages that follow. Our front end drops the rest of the line together
with its line end and then gives up the whole statement. The measurements do not fit one rule:

| Probe | Source | Real compiler |
|---|---|---|
| LEX62 | `9B =: b` / `1 =: a` / `2 =: b` | no code for `1 =: a`; `2 =: b` is compiled |
| LEX04 | `78B =: a` / `ENDROUTINE` | the `ENDROUTINE` is honoured (no further message) |
| LEX67 | `9B =: b` / `0.5B =: b` / `ENDROUTINE` | the `ENDROUTINE` is lost: `MISPLACED STATEMENT "ENDMODULE"` |
| LEX02 | `INTEGER : abc_` / `PROGRAM : main` / `INISTACK stack` | `PROGRAM : main` is lost: `MISPLACED STATEMENT "INISTACK"` |
| LEX31 | `IF a=2THEN 5=:a ENDIF` / `OUTPUT(...)` | `EXPECTS "THEN" ILLEGAL SYNTAX "END OF STATEMENT"` on the OUTPUT line |
| LEX65, LEX66 | five or six bad lines in a row | four messages, then silence to the end of the file |
| PRE04 | a bad token in an include file | the rest of the include file is not read |

"The next line is joined to the statement and the statement is skipped" explains LEX62, LEX02,
LEX31 and LEX67 but not LEX04. "The bad token is simply left out" explains LEX62, LEX04 and LEX31
but not LEX67 and not LEX02.

**How to find the cause:** read the scanner and the error routine in the disassembly of the
real compiler (`nd500/planc-500-g00.asm`): find the place that prints `ILLEGAL CHARACTER` and
follow what it does to the input buffer and to the parser's state. More probes alone have not
settled it.

## B2 - Follow-on messages in a statement that already has an error

**Seen in:** message comparison for probes DCL16, DCL20, DCL24, DCL26, DCL27, LEX40, LEX44,
LEX54 (`tests/oracle/TEXT-OPEN`).

**What is right today:** whether the program is in error, and the line of the first error, for
every probe.

**What is wrong:** after the first error in a statement the real compiler often goes on and
reports more (`ILLEGAL DATA TYPE "GO"`, a second `EXPECTS ")"`), and in some places it gives
fewer messages than we do (no `EXPRESSION DOES NOT STORE A VALUE` for a type word standing
alone). Single cases that are understood but not built:

- `name (` is always read as an index list, also when the name is not an array (LEX54);
- in the declaration part of a routine, `unknown : ...` is read as a declaration with an unknown
  type (`NOT PREVIOUSLY DECLARED`, DCL24), after the first statement it is a syntax error (DCL16);
- `a , b` at statement level gives one warning, not two (LEX44).

**How to find the cause:** the same reading of the real compiler's parser as for B1, plus one
probe per case.

## B3 - Real literals come out wrong when the real compiler runs under nd500x

**Seen in:** probes LEX46, GEN01 and the REAL probes of `docs/be-nd500/code-patterns.md` 9.1.

**What happens:** PLANC-500 G, run in the nd500x emulator, turns `1.5` and `2.5` into the same
bytes (`40 D0 00 00`), compiles `1.0 =: r` to a store of zero, and the programs print `0.00`.

**Not known:** whether the fault is in the compiler or in the emulator's floating point (the
compiler converts the literal with the machine's own real arithmetic while it runs).

**Effect here:** the oracle cannot be used for REAL constants or REAL output until this is
settled. Nothing in this repository works around it: REAL literals are kept as text by the
front end and no back end converts them yet.

**How to find the cause:** compile the same line with the real compiler on the second lane
(real SINTRAN on nd100x with the ND-5000 CPU, PLAN.md phase 0) and compare the object bytes.
If they differ, it is an nd500x defect and belongs in that repository's bug list.
