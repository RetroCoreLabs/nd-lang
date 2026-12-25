# E-FORTRAN-100 - the ND-100 FORTRAN 77 compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND FORTRAN Reference Manual, ND-60.145.7A EN.

**What it is for (from the manual):** it compiles ANSI FORTRAN 77 programs into BRF object files
for the ND-100. A linker such as [BRF-LINKER-C01](BRF-LINKER-C01.md) then makes the program
file.

**Status in sintranx:** compile, link and run give the same lines as real SINTRAN III (lane 2)
for the test program APPF2, except the CPU time. Lane 2's run is the application lane's
transcript in `~/app-keep/l2cg` (WSL). **The test root lacks a file the compiler needs** (see
below).

## Where it is

`(SYSTEM)E-FORTRAN-100:PROG` in the test root. It is a front part: after the source listing it
opens `FORTRAN-100-E00:PROG` for the rest of the work. That file is **not in the test root**. A
copy is in `~/sintranx-test/ARCHIVE/SYSTEM-2026-12-09/FORTRAN-100-E00.PROG` (md5 5fa3ac4c...).
The catalogue has it on the ND-10191 E00 floppies. Without it, COMPILE prints the listing, then
`NO SUCH FILE NAME`, and the compiler ends at `@`.

## Compile, link and run

The source is APPF2:SYMB (26 lines). It writes two numbers to a file, reads them back, asks for a
name and prints a sum, a product and a quotient.

```
@E-FORTRAN-100
ND-100/NORD-10 ANSI 77 FORTRAN COMPILER - 203053E
FTN: COMPILE APPF2:SYMB,1,"APPF2G:BRF"
   ... the listing, lines 1 to 26 ...
- CPU TIME USED: 3.2 SECONDS.  26 LINES COMPILED.
- NO MESSAGES
- PROGRAM SIZE=321 COMMON SIZE=0
FTN: EXIT
@
```

The `1` sends the listing to the terminal. The CPU time is not the same on every machine
(lane 2 printed 0.9 seconds).

Then link it with [BRF-LINKER-C01](BRF-LINKER-C01.md) and the 1-bank FORTRAN library, and run it:

```
@BRF-LINKER-C01
Brl: PROGRAM-FILE "PAPPF2G"
Brl: LOAD APPF2G
FREE: P 000501-177777
Brl: LOAD FORT32-1BANK-G02
FORTRAN-1BANK-G02 32-BIT FLOATING
Brl message: Chechsum error  5MCLS....22643
PLANC-1BANK-H00
FREE: P 044464-177777
Brl: EXIT
@PAPPF2G
NAME?
```

Type a name, for example `ABC`, and RETURN:

```
I=  12 J=  34 S=   46 K=   415 X=     .5667
L=[ABC                 ]
STOP 0
@
```

## Things to know

- `NAME?` is followed by a carriage return without a line feed. What you type is written over
  `NAME?` on the same line. Lane 2's transcript is a byte log, so it cannot show whether the
  real screen looks the same.
- The `Chechsum error` line (spelled so) is printed on lane 2 as well.
- COMPILE onto a BRF name that already exists answers `FILE ALREADY EXISTS` and `"APPF2G:BRF"`.
