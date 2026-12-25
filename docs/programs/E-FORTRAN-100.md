# E-FORTRAN-100 - the ND-100 FORTRAN 77 compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND FORTRAN Reference Manual, ND-60.145.7A EN.

**What it is for (from the manual):** it compiles ANSI FORTRAN 77 programs into BRF object files
for the ND-100. A linker such as [BRF-LINKER-C01](BRF-LINKER-C01.md) then makes the program
file.

**Status in sintranx:** compile, link and run give the same lines as real SINTRAN III
for the test program APPF2, except the CPU time. **The test root lacks a file the compiler needs** (see
below).

## Where it is

`(SYSTEM)E-FORTRAN-100:PROG` in the test root. It is a front part: after the source listing it
opens `FORTRAN-100-E00:PROG` for the rest of the work. That file is **not in the test root**. A
copy is on the floppy `10191E00-1S`.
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
(real SINTRAN III printed 0.9 seconds).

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

## A bigger example: a function, a subroutine and a file

The program from the "A bigger example" section of the [FORTRAN-100-A page](FORTRAN-100-A.md)
compiles and runs unchanged with this compiler. Put it in a file `APPBF:SYMB`.

```
@E-FORTRAN-100
FTN: COMPILE APPBF:SYMB,0,"APPBE:BRF"
- NO MESSAGES
- PROGRAM SIZE=337 COMMON SIZE=0
FTN: EXIT
@BRF-LINKER-C01
Brl: PROGRAM-FILE "PAPPBE"
Brl: LOAD APPBE
FREE: P 000521-177777
Brl: LOAD FORT32-1BANK-G02
FORTRAN-1BANK-G02 32-BIT FLOATING
Brl message: Chechsum error  5MCLS....22663
PLANC-1BANK-H00
FREE: P 044347-177777
Brl: EXIT
@PAPPBE
N=   1 SQ=     1
N=   2 SQ=     4
N=   3 SQ=     9
N=   4 SQ=    16
N=   5 SQ=    25
SUM=   385
STOP 0
@
```

The program writes the file `APPFO:SYMB`. Running it a second time, with the file there, gives the
same output. Not compared with real SINTRAN III.

## A one-line program with the E library from its own floppy

Both files this compiler needs are on the floppy `10191E00-1D`: the second part
`FORTRAN-100-E00:PROG` and its own library `FORT48-1BANK-E0:BRF`. The same floppy also holds
`FORT48-2BANK-E0`, `FORT32-1BANK-E0` and `FORT32-2BANK-E0`. Neither of the two needed files is in
the test root. With both copied into `(SYSTEM)` (a private copy of the root, not the test root), this
works on sintranx m12. Not compared with real SINTRAN III.

The source `HF1:SYMB`:

```
      PROGRAM H1
      WRITE(1,10)
10    FORMAT(' HELLO FTN')
      END
```

```
@E-FORTRAN-100
FTN: COMPILE HF1,0,"HF1"
- CPU TIME USED: 0.4 SECONDS.  4 LINES COMPILED.
- NO MESSAGES
- PROGRAM SIZE=57 COMMON SIZE=0
FTN: EXIT
@NRL-1935L
RELOCATING LOADER LDR-1935J
*PROG-FILE "PHF1"
*LOAD HF1
FREE: 000071-177777
*LOAD FORT48-1BANK-E0
FREE: 036726-177777
*EXIT
@PHF1
HELLO FTN
@
```

With the older libraries instead (`FTNLIBR-2091F` and `FTNRTLIBR-2092F`), the loader leaves
`5INIT`, `5EXCEPT`, `5FIO`, `5CLS`, `5XCLO`, `5LEAV`, `5FIO_BL` and `5EXCINF` undefined, and the program
does not run. Those libraries belong to the older FTN compiler.

## Things to know

- `NAME?` is followed by a carriage return without a line feed. What you type is written over
  `NAME?` on the same line. The reference run on real SINTRAN III was kept as a byte log, so it cannot show whether the
  real screen looks the same.
- The `Chechsum error` line (spelled so) is printed on real SINTRAN III as well.
- COMPILE onto a BRF name that already exists answers `FILE ALREADY EXISTS` and `"APPF2G:BRF"`.
