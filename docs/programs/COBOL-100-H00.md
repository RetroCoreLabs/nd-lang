# COBOL-100-H00 - the ND-100 COBOL compiler, version H

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.144.3, the COBOL Reference Manual. Its examples show
`ND-100 COBOL COMPILER - ND-10176H`.

**What it is for:** it compiles COBOL source into a BRF object file. The program calls itself
`ND-100 COBOL Compiler  -  ND-10176H`. Its prompt is `*`.

**Status in sintranx:** starts, and stops part way through a compile in the same place as on real
SINTRAN III (lane 2). Nothing has been compiled with it.

## Where it is

`(SYSTEM)COBOL-100-H00:PROG` in the test root, with `COBOL-ERRORS-H00:DATA`.

## What happens

With the program `HELLOCB:SYMB` from the [COBOL version A](COBOL-A.md) page:

```
@COBOL-100-H00

ND-100 COBOL Compiler  -  ND-10176H

*COMPILE HELLOCB:SYMB,1,"HELLOCB2:BRF"

ND-100 COBOL Compiler  -  ND-10176H     TIME: ...     DATE: ...
  SOURCE FILE: HELLOCB:SYMB
  OBJECT FILE: "HELLOCB2:BRF"
  MODES:       2-BANK

      1        IDENTIFICATION DIVISION.
      2        PROGRAM-ID. HELLOCB.
      3        ENVIRONMENT DIVISION.
      4        DATA DIVISION.
      5        WORKING-STORAGE SECTION.
      6        77  A    PIC 9(3) VALUE 12.
```

After line 6 nothing more comes, and there is no prompt. Real SINTRAN III stops in the same place
with the same lines and gives no prompt for at least 60 seconds. Press ESCAPE to leave it.

## Things to know

- Why it stops is not known, on either system. Use [COBOL version A](COBOL-A.md) to compile and
  run a COBOL program.
- `COMPILE` into an object file that already exists, with quotes, answers `FILE ALREADY EXISTS`.
