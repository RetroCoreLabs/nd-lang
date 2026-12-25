# PLANC-100-A-I01 - the ND-100 PLANC compiler, version A-I01

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not known for this version. The PLANC language is described in ND-60.117.5, as for
[PLANC-100-C](PLANC-100-C.md) and [PLANC-100-F00](PLANC-100-F00.md).

**What it is for:** it compiles PLANC source into a BRF object file. Its prompt is `*`.

**Status in sintranx:** compile, link and run work. Not compared with real SINTRAN III.

## Where it is

In the test root as `(SYSTEM)PLANC-100-A-I01:PROG`, with its run-time library
`(SYSTEM)PLANC-1BANK-I01:BRF`.

## Example: two routines and a loop

Put this in `APPP5:SYMB`:

```
MODULE appq5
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

Compile. The `1` as list file lists the source on the terminal, line by line, then:

```
@PLANC-100-A-I01
*COMPILE APPP5:SYMB,1,"APPP5:BRF"
     1  MODULE appq5
...
    28  ENDMODULE
     28 Lines compiled.  No diagnostics.
*EXIT
@
```

Link with [BRF-LINKER-C01](BRF-LINKER-C01.md) and run:

```
@BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: PROGRAM-FILE "PAPPP5"
Brl: LOAD APPP5:BRF
FREE: P 000634-177777
Brl: LOAD PLANC-1BANK-I01
FREE: P 004121-177777
Brl: EXIT
@PAPPP5
N=1 SQ=1
N=2 SQ=4
N=3 SQ=9
N=4 SQ=16
N=5 SQ=25
SUM=385
@
```

`'$'` in `OUTPUT(1,'A','$')` ends the line.
