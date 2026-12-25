# BASIC - the BASIC compiler in the test root

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.071.01D, the NORD-10 BASIC Compiler Reference Manual (see the
[BASIC-H00 page](BASIC-H00.md) for how far it fits). This program prints the same banner as
BASIC-H00: `- BASIC COMPILER, JANUARY 85.`

**What it is for:** you type a BASIC program with line numbers, then `RUN` it straight away.

**Status in sintranx:** a program with a function, a loop and a subroutine runs, and `EXIT` leaves.
Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)BASIC:PROG` in the test root. Start it by the name `BASIC`. The floppy version
`BASIC-H00:BPUN` is on its own page.

## Use

```
@BASIC
- BASIC COMPILER, JANUARY 85.
READY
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
RUN
 1  1
 2  4
 3  9
 4  16
 5  25
 6  36
 7  49
 8  64
 9  81
 10  100
SUM= 385
STOP IN LINE 70
EXIT
@
```

## What does not work yet

- Nothing known to be wrong. File statements were not tried.
