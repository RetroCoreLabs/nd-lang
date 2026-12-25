# BASIC-H00 - the BASIC compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.071.01D, the NORD-10 BASIC Compiler Reference Manual. That manual describes the
January 1981 version; this program calls itself `- BASIC COMPILER, JANUARY 85.` So the manual is
for an older version, and how far it fits this one is NOT VALIDATED.

**What it is for:** you type a BASIC program with line numbers, then `RUN` it straight away.

**Status in sintranx:** the commands below work. Not compared with real SINTRAN III.

## Where it is

It is not in the test root. It comes from the floppy `REENT-2` as `BASIC-H00:BPUN`. A copy is in
`~/app-keep/old-m8/fl/`. (The root has another one, `BASIC:PROG`, which was not tried.)

## Use

A BPUN file is started with `LOAD-BINARY`. Typing the name alone also worked for the application
lane.

```
@LOAD-BINARY BASIC-H00
- BASIC COMPILER, JANUARY 85.
READY
10 PRINT 3*7
20 PRINT 12+34
30 END
LIST
10 PRINT 3*7
20 PRINT 12+34
30 END
READY
RUN
 21
 46

READY
EXIT
@
```

- A line that starts with a number is stored in the program. It prints nothing.
- `LIST` shows the program, `RUN` runs it, `EXIT` goes back to `@`.

## Things to know

- Saving and loading a program, and the other commands in the manual, were not tried.
