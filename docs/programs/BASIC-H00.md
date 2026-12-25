# BASIC-H00 - the BASIC compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.071.01D, the NORD-10 BASIC Compiler Reference Manual. That manual describes the
January 1981 version; this program calls itself `- BASIC COMPILER, JANUARY 85.` So the manual is
for an older version, and how far it fits this one is not known.

**What it is for:** you type a BASIC program with line numbers, then `RUN` it straight away.

**Status in sintranx:** the commands below work. Not compared with real SINTRAN III.

## Where it is

It is not in the test root. It comes from the floppy `REENT-2` as `BASIC-H00:BPUN`. (The root has another one, `BASIC:PROG`; see the [BASIC page](BASIC.md).)

## Use

A BPUN file is started with `LOAD-BINARY`. Typing the name alone also works.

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

## A bigger example: a function, a loop and a subroutine

Type these lines at `READY`:

```
10 DEF FNS(X)=X*X
20 T=0
30 FOR I=1 TO 10
40 GOSUB 100
50 NEXT I
60 PRINT "SUM=";T
70 STOP
100 T=T+FNS(I)
110 PRINT I;FNS(I)
120 RETURN
200 END
```

`RUN` prints ` 1  1`, ` 2  4` and so on to ` 10  100`, then ` SUM= 385` and `STOP IN LINE 70`.

`END` must be the last line. With `70 END` and the subroutine after it, `RUN` says `END MISSING`.
File statements were not tried. Not compared with real SINTRAN III.

## Things to know

- Saving and loading a program, and the other commands in the manual, were not tried.
