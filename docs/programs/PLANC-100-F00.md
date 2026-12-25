# PLANC-100-F00 - the PLANC compiler for the ND-100, version F

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.117.5, the PLANC Reference Manual (the same manual as for
[PLANC-100-C](PLANC-100-C.md)). Which version of the compiler that manual describes is NOT VALIDATED.

**What it is for:** it compiles PLANC source into a BRF object file for the ND-100. The program
calls itself `- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F`. PLANC-100-C in the test root
is version E (`JANUARY 20, 1984`).

**Status in sintranx:** compile, link and run work. Not compared with real SINTRAN III.

## Where it is

It is not in the test root. It comes from the floppy `10309F00-1S`, as two files:
`PLANC-100-F00:PROG` (the compiler) and `PLANC-1BANK-F00:BRF` (its run-time library for one-bank
programs). Copies are in `~/app-keep/pf00-m8/fl/`.

## Compile

The source is the 9-line test program `APPP3:PLNC` (the same program as on the PLANC-100-C page,
with one comment line more). A copy is in `~/app-ue/p3sx/`.

```
@PLANC-100-F00
- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F
*COMPILE APPP3:PLNC,"APPP3:LIST","APPP3"
      9 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
      9 LINES COMPILED.       0 DIAGNOSTICS.
@
```

The three parts of `COMPILE` are: source file, list file, object file. The quotes make a new file.
`EXIT` prints the count again and goes back to `@`.

## Link and run

With [NRL-1935L](NRL-1935L.md):

```
@NRL-1935L
RELOCATING LOADER LDR-1935J
*PROG-FILE "PAPPF"
*LOAD APPP3,PLANC-1BANK-F00
FREE: 001572-177777
*EXIT
@PAPPF
HELLO, WORLD
@
```

The application lane also linked it with [BRF-LINKER-C01](BRF-LINKER-C01.md)
(`LOAD APPP3:BRF`, `LOAD PLANC-1BANK-F00`, `FREE: P 001572-177777`) and with NRL and the
root's `PLANC-1BANK-I01` (`FREE: 001562-177777`). Both printed `HELLO, WORLD`. Those two were not
run again for this page.

## Things to know

- The source must be a SINTRAN text file. A host text file with plain line feeds gives
  `*** ERROR   - LINE IS TOO LONG` and `(PARITY ERRORS)`. Then NRL says `NO MAIN ENTRY.` and stays
  at its `*` prompt; press ESCAPE to leave it.
- `COMPILE` into an object file that already exists, with quotes, answers `FILE ALREADY EXISTS`.
