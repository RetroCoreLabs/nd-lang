# MULTI-FUNCTION - show the machine and SINTRAN version

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known.

**What it is for:** it prints what kind of computer and which SINTRAN III it runs on. Its first line
says it belongs to the "Sintran-III J-version VSE/VSX installation JULY 3, 1985".

**Status in sintranx:** runs and prints its report. Not compared with real SINTRAN III.

## Where it is

In the test root as `(SYSTEM)MULTI-FUNCTION:PROG`.

## Run it

```
@(SYSTEM)MULTI-FUNCTION
Sintran-III J-version VSE/VSX installation JULY 3, 1985
Cpu number       : -18357
Computer         : ND-100 with 48 bit floating point arithmetic
Instruction set  : Commercial extended with "micro-segadm" (CX)
Operating system : Sintran-III VSX-500 L-version
Revision level   : 037475
Generated        : 88.12.16
--- Not Sintran III J-version ---
@
```

The last line says the system is not the J version this installation was made for; the program
then ends.
