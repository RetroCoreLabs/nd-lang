# BRF-LINKER-C01 - the BRF linker for ND-100 programs

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found in NDInsight. The program calls itself `- BRF Linker -  210721C01`.

**What it is for:** it joins BRF object files (from [E-FORTRAN-100](E-FORTRAN-100.md),
[PLANC-100-C](PLANC-100-C.md) and other ND-100 compilers) and their run-time libraries into a
program file you can start by name. This is taken from how the compilers' runs use it, **not from
a manual: NOT VALIDATED**.

**Status in sintranx:** the lines it printed for the FORTRAN program APPF2 and for the PLANC
program APPP3 are the same as on real SINTRAN III (lane 2). See the FORTRAN and PLANC pages.

## Where it is

`(SYSTEM)BRF-LINKER-C01:PROG` in the test root.

## Use

```
@BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: PROGRAM-FILE "PAPPP3"
Brl: LOAD APPP3:BRF
FREE: P 000220-177777
Brl: LOAD PLANC-1BANK-I01
PLANC-1BANK-I01
FREE: P 001562-177777
Brl: EXIT
@
```

- `PROGRAM-FILE "name"` names the new program file (the quotes make a new file).
- `LOAD` reads one BRF file: your program first, then the library.
- `FREE:` shows the memory still free after each load.
- `EXIT` writes the program and goes back to `@`.
