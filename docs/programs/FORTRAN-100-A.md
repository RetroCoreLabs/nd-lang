# FORTRAN-100-A - the ND-100 FORTRAN 77 compiler, version A

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-10191A, the program description "Fortran for ND-100/NORD-10" (82.06.11). It lists
the compiler `FORTRAN-100` (203053A) and the run-time libraries `FORTRAN-1BANK`, `F32FORT-1BANK`
and `F32FORT-2BANK`. The language itself is in ND-60.145.7A, the same as for
[E-FORTRAN-100](E-FORTRAN-100.md) (version E).

**What it is for:** it compiles FORTRAN 77 source into a BRF object file. The program calls itself
`ND-100 ANSI 77 FORTRAN COMPILER - 203053A`. Its prompt is `FTN:`.

**Status in sintranx:** compile, link and run work with the one-bank library. Not compared line by
line with real SINTRAN III. **Fault:** the two-bank library, see "Things to know".

## Where it is

It is not in the test root. It comes from the ND-10191A floppies: `FORTRAN-100-A:PROG`, and
`F32FORT-1BANK-A:BRF` from `ND-10191A-PART3`. (`FORTRAN-100-A:PROG` is on `ND-10191A-PART1`.)

## The program

The test program `APPF2:SYMB` (26 lines; it asks for a name and prints some sums). It is `tools/image/nd100-probes/APPF2.FTN` in this repository.

## Compile

```
@FORTRAN-100-A
ND-100 ANSI 77 FORTRAN COMPILER - 203053A
FTN:COMPILE APPF2:SYMB,0,"APPF2A:BRF"
- CPU TIME USED: 2.4 SECONDS.  26 LINES COMPILED.
- NO MESSAGES
- PROGRAM SIZE=301 COMMON SIZE=0
FTN:EXIT
@
```

## Link and run

```
@BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: PROGRAM-FILE "PAPPF2A"
Brl: LOAD APPF2A
FREE: P 000455-177777
Brl: LOAD F32FORT-1BANK-A
FREE: P 033242-177777
Brl: EXIT
@PAPPF2A
NAME?
RONNY HELLO
I=  12 J=  34 S=   46 K=   415 X=     .5667
L=[RONNY HELLO         ]
STOP 0
@
```

## A bigger example: a function, a subroutine and a file

This program writes five lines to a file `APPFO:SYMB` with `OPEN(UNIT=,FILE=)`, reads them back,
and prints a sum computed by a subroutine. Put it in a file `APPBF:SYMB`:

```
      PROGRAM BIGF
      INTEGER I, N, ISQ, ISUM, K
      EXTERNAL ISQ
      OPEN(UNIT=20,FILE='APPFO:SYMB')
      DO 10 I=1,5
         WRITE(20,100) I, ISQ(I)
   10 CONTINUE
      CLOSE(20)
      OPEN(UNIT=21,FILE='APPFO:SYMB')
      DO 20 I=1,5
         READ(21,100) N, K
         WRITE(1,200) N, K
   20 CONTINUE
      CLOSE(21)
      CALL TOTAL(10, ISUM)
      WRITE(1,300) ISUM
  100 FORMAT(I4,I6)
  200 FORMAT(' N=',I4,' SQ=',I6)
  300 FORMAT(' SUM=',I6)
      STOP
      END
      INTEGER FUNCTION ISQ(N)
      INTEGER N
      ISQ = N*N
      RETURN
      END
      SUBROUTINE TOTAL(K, IS)
      INTEGER K, IS, I, ISQ
      IS = 0
      DO 30 I=1,K
         IS = IS + ISQ(I)
   30 CONTINUE
      RETURN
      END
```

```
@FORTRAN-100-A
FTN:COMPILE APPBF:SYMB,0,"APPBA:BRF"
- CPU TIME USED: 2.6 SECONDS.  34 LINES COMPILED.
- NO MESSAGES
- PROGRAM SIZE=332 COMMON SIZE=0
FTN:EXIT
@BRF-LINKER-C01
Brl: PROGRAM-FILE "PAPPBA"
Brl: LOAD APPBA
FREE: P 000514-177777
Brl: LOAD F32FORT-1BANK-A
FREE: P 033301-177777
Brl: EXIT
@PAPPBA
N=   1 SQ=     1
N=   2 SQ=     4
N=   3 SQ=     9
N=   4 SQ=    16
N=   5 SQ=    25
SUM=   385
STOP 0
@
```

Not compared with real SINTRAN III.

## Things to know

- Compile with list `0` (one-bank mode) and link the **1-bank** library.
- **Fault (seen in an earlier run, not repeated for this page):** linking with `F32FORT-2BANK-A`
  prints `Brl message: Mixed one/two bank routines`, and the program then stops with
  `[STOP] ErrorMessage (65B) for error number 135333B: not measured on SINTRAN III`. What real
  SINTRAN does with that link is NOT VALIDATED.
