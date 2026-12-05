# The words nd500-as does not know, on the real ND-500 Assembler 2.15 (2026-12-05)

Question: PLANC-500 G accepts `MHOLE`, `SSMOV`, `WHOLE`, `PLCCN` and `NCPLC` in inline assembly
(`PLAN.md` D4), and nd500-as (pcc-nd500) does not know them. Does the real ND-500 Assembler know them,
so that it can say which bytes they are?

Method: the source below, run with `tools/oracle/asm500-oracle.sh` and `ASM500_CODE=1` (LIST
GENERATED-CODE), on the real `ASSEMBLER-500:PROG`, `ND-500 ASSEMBLER 2.15, 13 JANUARY 1982.`, in nd100x
shell mode (no SINTRAN; ndmonlib answers the monitor calls).

```
MODULE WORDS
  MAIN START
LEAVE: EQU 37B9 + 0B
STK: STACK FIXED
AA: W DATA 0
BB: W DATA 0
CC: W DATA 0
ENDSTACK
START: INIT STK,#SCLC,100
  MHOLE
  SSMOV
  WHOLE B.AA,B.BB,B.CC
  PLCCN B.AA,B.BB,B.CC
  NCPLC B.AA,B.BB,B.CC
  WHOLE B.AA,B.BB
  CALLG LEAVE,0
ENDMODULE
```

## Result

Every one of the six lines is `OPERATION NOT RECOGNIZED`; the summary is `6 ERRORS DETECTED`. The lines
around them assembled: `INIT STK,#SCLC,100` is 334 315 040 315 144, `CALLG LEAVE,0` is 265 317
37000000000 000 (octal, as the listing prints them).

```
  10                                                MHOLE
**** WORDS, START+1: OPERATION NOT RECOGNIZED
  11                                                SSMOV
**** WORDS, START+2: OPERATION NOT RECOGNIZED
  12                                                WHOLE B.AA,B.BB,B.CC
**** WORDS, START+3: OPERATION NOT RECOGNIZED
  13                                                PLCCN B.AA,B.BB,B.CC
**** WORDS, START+4: OPERATION NOT RECOGNIZED
  14                                                NCPLC B.AA,B.BB,B.CC
**** WORDS, START+5: OPERATION NOT RECOGNIZED
  15                                                WHOLE B.AA,B.BB
**** WORDS, START+6: OPERATION NOT RECOGNIZED
```

`WHOLE` with the two operands of the manual is not known either, so the number of operands is not the
reason.

## What follows

- The assembler of January 1982 has none of these words; PLANC-500 G (a later product) knows them. The
  real assembler cannot be the reference for their bytes. The only real source is the object PLANC-500 G
  writes for them (`MHOLE` is FE 9F, `SSMOV` FE 77, `PLAN.md` D4).
- Not measured: a later assembler version. Only 2.13 (the archive) and 2.15 (the owner's copy) are known.

## A trap when reading the listing

The listing is copied out with SINTRAN's even parity in bit 7 (the script puts it back with `ndparity
UNFLAG`). Read it with `tr '\200-\377' '\000-\177'` (clear bit 7), not `tr -d '\200-\377'`: deleting the
bytes with bit 7 set removes about half of the letters.
