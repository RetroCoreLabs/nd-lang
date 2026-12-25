# PLANC-100-C - the PLANC compiler for the ND-100

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** PLANC Reference Manual, ND-60.117.5 EN.

**What it is for (from the manual):** PLANC is Norsk Data's programming language for system
programs. The compiler turns a PLANC source file into a BRF object file, which a linker then
makes into a program.

**Status in sintranx:** the start screen is the same as on real SINTRAN III (section 23 of
the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`)). Compiling, linking
and running the test program APPP3 print the same lines as real SINTRAN III. The reference is the
section "Lane-2 references for PLANC-100-C and PLANC-100-I01 with APPP3" of
the test-system page (`docs/measurements/test-system-layout-2026-12-13.md`). One line differs only
because the source here leaves out one comment line of the reference source (see below).

## Where it is

`(SYSTEM)PLANC-100-C:PROG` in the test root. The floppy ND-10309E holds it. The run-time library
used below, `PLANC-1BANK-I01:BRF`, is in the test root too.

## Start it

```
@PLANC-100-C
- ND-100 PLANC COMPILER - JANUARY 20, 1984   VERSION E
*
```

`*` is the compiler's prompt. `HELP` lists its commands (COMPILE, EXIT, INCLUDE, LIST, LOAD,
PROG-FILE and more). `EXIT` goes back to `@`.

## Write the program

Write these 7 lines with [PED](PED-ENG-J.md) into a new file `APPP3:SYMB`, one line at a time:

```
MODULE appp3
INTEGER ARRAY : stack(0:100)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','HELLO, WORLD$')
ENDROUTINE
ENDMODULE
```

Type the `$` at the end of the text as it stands; the program then prints `HELLO, WORLD` on a
line of its own. What `$` means to PLANC is not covered here.

## Compile

```
@PLANC-100-C
*COMPILE APPP3:SYMB,"APPP3:LIST","APPP3:BRF"
      8 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
      8 LINES COMPILED.       0 DIAGNOSTICS.
@
```

The quotes make the new files `APPP3:LIST` (the listing) and `APPP3:BRF` (the object code).
Real SINTRAN III compiled the same program with one comment line more and printed `9 LINES COMPILED.`

The source must be a SINTRAN text file with even parity on every character (the file made by
PED is). A file written without parity compiles too, but the line reads
`LINES COMPILED. (PARITY ERRORS)       0 DIAGNOSTICS.`. The line count also adds up over the
compiles in one start of the compiler: compiling the 7-line program a second time without EXIT
in between shows `16 LINES COMPILED.`

## Link and run

With [BRF-LINKER-C01](BRF-LINKER-C01.md) and the 1-bank PLANC library:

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
@PAPPP3
HELLO, WORLD
@
```

Both `FREE:` lines are the same as on real SINTRAN III.

## A bigger example: two routines and a loop

Put this in a file `APPP4:SYMB` (28 lines):

```
MODULE appp4
INTEGER ARRAY : stack(0:200)
ROUTINE VOID, INTEGER (INTEGER) : sq(n)
  n*n RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER) : total(k)
  INTEGER : i, s
  0 =: s
  FOR i IN 1:k DO
    s + sq(i) =: s
  ENDFOR
  s RETURN
ENDROUTINE
PROGRAM : main
  INTEGER : i
  INISTACK stack
  FOR i IN 1:5 DO
    OUTPUT(1,'A','N=')
    OUTPUT(1,'I',i)
    OUTPUT(1,'A',' SQ=')
    OUTPUT(1,'I',sq(i))
    OUTPUT(1,'A','$')
  ENDFOR
  OUTPUT(1,'A','SUM=')
  OUTPUT(1,'I',total(10))
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

The `1` in `COMPILE` lists the program on the terminal; the last line of the list is the count.

```
@PLANC-100-C
*COMPILE APPP4:SYMB,1,"APPP4:BRF"
     29 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
@BRF-LINKER-C01
Brl: PROGRAM-FILE "PAPPP4"
Brl: LOAD APPP4:BRF
FREE: P 000653-177777
Brl: LOAD PLANC-1BANK-I01
PLANC-1BANK-I01
FREE: P 004140-177777
Brl: EXIT
@PAPPP4
N=1 SQ=1
N=2 SQ=4
N=3 SQ=9
N=4 SQ=16
N=5 SQ=25
SUM=385
@
```

Not compared with real SINTRAN III.

## Things to know

- `PLANC-LIB:NRF` in the test root is the ND-500 library (for [PLANC-500-G00](PLANC-500-G00.md)).
  An ND-100 linker refuses it: [NRL-1935L](NRL-1935L.md) answers `ILLEGAL BRF-CONTROL NO.`.
- NRL-1935L also links APPP3, with `LOAD APPP3,PLANC-1BANK-I01`.
- The newer compiler version F is on the [PLANC-100-F00](PLANC-100-F00.md) page.
  That way has not been compared with real SINTRAN III.
