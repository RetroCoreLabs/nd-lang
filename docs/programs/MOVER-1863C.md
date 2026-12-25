# MOVER-1863C - the moving memory test

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program explains itself when you answer `N` to its first question.

**What it is for:** a memory test, `HAR-1863C`, dated 29 April 1977. It tests an area of memory
while it moves its own code around in that area, so that every word gets tested, also the words
the program itself sat on. Under SINTRAN III it tests the program's own 64K address space.

**Status in sintranx:** it asks its questions, places itself in the area, and runs the test with
no error messages until you stop it. Not compared with real SINTRAN III.

## Where it is

`(BPUN-FILES)MOVER-1863C:BPUN` in the test root.

## Use

```
@LOAD-BINARY (BPUN-FILES)MOVER-1863C
MOVING MEMORY TEST PROGRAM
HAR-1863C    APRIL 29, 1977
MAXIMAL MEMORY ADDRESS: 177777
DO YOU KNOW THIS PROGRAM (Y OR N) ? Y
FLYTT: 0
ADDRN: 100000
ADDRX: 177777
PROGN (ADDRS. FROM 1 TO 002735 ARE ILLEGAL): 100000
FILE NAME FOR ERROR MESSAGES: TERMINAL
ERROR MESSAGES WILL APPEAR AS 4 NUMBERS:
PROGN   FAILING ADDRESS   EXPECTED CONTENTS   WRONG CONTENTS
```

The Y or N answer is one key, with no RETURN. `N` prints the explanation of the questions:

- `FLYTT` is how many words the program moves between tests: 0 (no move), or plus or minus
  1, 2, 4, 10, 20, 40, 100, 200 or 400 (octal).
- `ADDRN` and `ADDRX` are the lowest and highest address of the area to test.
- `PROGN` is where the program is first placed. It must be inside the area. With a move size other
  than 0, `ADDRN`, `ADDRX`+1 and `PROGN` must all divide by `FLYTT`.

The program then runs until you press ESCAPE. In 30 seconds it printed no error lines. ESCAPE gave
`USER BREAK AT  100235B`, an address inside the tested area where the program now runs.

## Limits

- Only a move size of 0 was run. Not compared with real SINTRAN III.
- What the program prints when a test round ends, if anything, is not known.
