# FORTRAN-100-F02 - the ND-100 FORTRAN 77 compiler, version F02

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not known for this version. The language is in ND-60.145.7A, as for
[FORTRAN-100-A](FORTRAN-100-A.md) and [E-FORTRAN-100](E-FORTRAN-100.md).

**What it is for:** it compiles FORTRAN 77 source into a BRF object file. The program calls itself
`ND-100/NORD-10 ANSI 77 FORTRAN COMPILER - 203053F02`. Its prompt is `FTN:`.

**Status in sintranx:** compile, link and run work. Not compared with real SINTRAN III.

## Where it is

In the test root as `(SYSTEM)FORTRAN-100-F02:PROG`, with its 2-bank run-time library
`(SYSTEM)FORT48-2BANK-F02:BRF`. The same files are on the floppy `210191F02-XX-01D`.
Linking is done with `NRL-1935L` (the relocating loader, also in SYSTEM).

## Example: a function, a subroutine and a file

Put this in `APPF1:SYMB`:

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

Compile:

```
@FORTRAN-100-F02
ND-100/NORD-10 ANSI 77 FORTRAN COMPILER - 203053F02
FTN: COMPILE APPF1,0,"APPF1"
- CPU TIME USED: 3.0 SECONDS.  34 LINES COMPILED.
- NO MESSAGES
- PROGRAM SIZE=144 DATA SIZE=199 COMMON SIZE=0
FTN: EXIT
@
```

The three parts of `COMPILE` are: source file, list file (`0` means no list), object file.

Link and run:

```
@NRL-1935L
RELOCATING LOADER LDR-1935J
*PROG-FILE "PAPPF1"
*LOAD APPF1
FREE: 000220-177777 .... FREE DATA AREA: 000305-177777
*LOAD FORT48-2BANK-F02
FREE: 033416-177777 .... FREE DATA AREA: 007616-177777
*EXIT
@PAPPF1
N=   1 SQ=     1
N=   2 SQ=     4
N=   3 SQ=     9
N=   4 SQ=    16
N=   5 SQ=    25
SUM=   385
STOP 0
@
```

The `FREE DATA AREA` lines show the program is linked as 2-bank: code and data in separate banks.

## Things to know

- Load the **2-bank** library. `FORT48-1BANK-F02` is not in the test root, and it was not tried.
