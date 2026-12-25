# COBOL version A - the NORD-10/ND-100 COBOL compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not checked. NDInsight has ND-60.089.03, the NORD-10 COBOL Reference Manual (May 1979);
whether it describes this version is NOT VALIDATED.

**What it is for:** it compiles COBOL source into a BRF object file. The program calls itself
`NORD-10/100 COBOL COMPILER - 203075A`. Its prompt is `*`.

**Status in sintranx:** compile, link and run work. Not compared with real SINTRAN III.

## Where it is

It is not in the test root. It comes from the ND-10176A floppies. The compiler must be in SYSTEM as
`COBOL:PROG`; the library is `COBLIB:BRF` from `ND-10176A-PART3`. Copies are in
`~/app-keep/old-m8/fl/COBOL.PROG` and `~/app-keep/oldl-m8/fl/COBLIB.BRF`. The root already has
`COBOL-ERRORS-H00:DATA`.

## The program

`HELLOCB:SYMB`, 13 lines. A copy is in `~/app-keep/l2cg-in/`. To type it yourself in
[PED](PED-ENG-J.md), each line starts in column 8:

```
       IDENTIFICATION DIVISION.
       PROGRAM-ID. HELLOCB.
       ENVIRONMENT DIVISION.
       DATA DIVISION.
       WORKING-STORAGE SECTION.
       77  A    PIC 9(3) VALUE 12.
       77  B    PIC 9(3) VALUE 34.
       77  C    PIC 9(4).
       PROCEDURE DIVISION.
       P1.
           ADD A B GIVING C.
           DISPLAY "HELLO FROM COBOL C=" C.
           STOP RUN.
```

## Compile

```
@COBOL
NORD-10/100 COBOL COMPILER - 203075A
*COMPILE HELLOCB:SYMB,0,"HELLOCB:BRF"
*** NO ERROR MESSAGES ***
*EXIT
@
```

`COMPILE` takes source file, list file (`0` none, `1` the terminal) and object file. With `1` the
listing of all 13 lines comes on the screen. `HELP` lists the commands.

## Link and run

```
@BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: PROGRAM-FILE "PHELLOCB"
Brl: LOAD HELLOCB
FREE: P 000540-177777
Brl: LOAD COBLIB
FREE: P 006001-177777
Brl: EXIT
@PHELLOCB
HELLO FROM COBOL C=0046
@
```

## Things to know

- The newer [COBOL-100-H00](COBOL-100-H00.md) in the test root stops on this same program, also on
  real SINTRAN III.
