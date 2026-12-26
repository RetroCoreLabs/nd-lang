# PLANC-500-G00 - the PLANC compiler for the ND-500

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** PLANC Reference Manual, ND-60.117.5 EN (the language). NDInsight also has a working
guide, Developer/ND500/PLANC-500-COMPILER-GUIDE.md.

**What it is for (from the manual):** it compiles PLANC programs for the ND-500 into NRF object
files. The ND Linker ([LINKER-B01](LINKER-B01.md)) makes them into a domain, the ND-500's form of
a program, which you start with `ND <domain>`.

**Status in sintranx:** every line of the compile, link and run below is the same as on real
SINTRAN III. One
step differs only because the test root already has it done (see "Set up the compiler").

## Where it is

`(SYSTEM)PLANC-500-G00:DOM` in the test root.

## Set up the compiler

The compiler is started by the name `PLANC-500`, which the ND-500 Monitor must know:

```
@DUMP-PROGRAM-REENTRANT ND-500-MONITOR,(SYSTEM)ND-500-MON-J:PROG,N5MON
NAME ALREADY USED ON REENTRANT SUBSYSTEM
@ND-500-MONITOR
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: DEFINE-STANDARD-DOMAIN PLANC-500 (SYSTEM)PLANC-500-G00
ND-5000: EXIT
@
```

The first line makes `ND-500-MONITOR` a command. The test root already has it, so sintranx
answers `NAME ALREADY USED ON REENTRANT SUBSYSTEM`; on a fresh real SINTRAN III machine the line printed
nothing. You can skip it.

## Compile, link and run

The source HELLO500:PLNC (8 lines) prints one line:

```
MODULE hello
INTEGER ARRAY : stack(0:300)
BYTES : msg(0:23) := 'HELLO FROM PLANC-500 ...'
PROGRAM : main
INISTACK stack
OUTPUT(1,'A24',msg)
ENDROUTINE
ENDMODULE
```

```
@ND PLANC-500
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500-O:NRF"
      9 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
      9 LINES COMPILED.       0 DIAGNOSTICS.
@
```

Then link it with [LINKER-B01](LINKER-B01.md) and run it:

```
@ND HELLO-L
HELLO FROM PLANC-500 ...
@
```

## Let the linker load the library

`CLOSE` in the linker runs the PLANC auto job, which loads the PLANC library by itself. Here the
compiler is started by its domain name, so the set-up above is not needed:

```
@ND PLANC-500-G00
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*COMPILE HELLO500,"HELLO500:LIST","HELLO500"
      9 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
@ND LINKER-B01
NDL(ADV): OPEN-DOMAIN "HELLO500"
NDL(ADV): LOAD HELLO500
Program:.........64B P01   Data:..........2354B D01
NDL(ADV): CLOSE
NDL(ADV): PLANC Auto Job  -  Link/load part.
NDL(ADV): SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY
PLANC-LIB-F00
Program:.......1326B P01   Data:..........2354B D01
NDL(ADV): EXIT
@ND HELLO500
HELLO FROM PLANC-500 ...
@
```

## A file and a typed line

The program `APPQ5:PLNC` (in the repository as `tools/image/nd500-probes/APPQ5.PLNC`, 31 lines) writes 12 and
34 to `APPQ5D:DATA`, reads them back, asks `NAME?`, reads a line, and prints the sum, a product and a quotient.
The ND-500 must be ready first (`ND-500-MONITOR`, then `LOAD-CONTROL-STORE,,,,`, `START-SWAPPER`, `EXIT`):

```
@CREATE-FILE APPQ5D:DATA,0
@PLANC-500-G00
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*COMPILE APPQ5:PLNC,"APPQ5:LIST","APPQ5:NRF"
     31 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
@SET-TERMINAL-TYPE ,2
@LINKER-B01
NDL(ADV): OPEN-DOMAIN "APPQ5"
NDL(ADV): LOAD APPQ5
Program:.......1424B P01   Data:..........3414B D01
NDL(ADV): CLOSE
PLANC Auto Job  -  Link/load part.
NDL(ADV): SPECIAL-LOAD            (SYSTEM)PLANC-LIB    LIBRARY
PLANC-LIB-F00
Program:.......6736B P01   Data:..........3714B D01
NDL(ADV): EXIT
@APPQ5
NAME?
RONNY HELLO
A=  12 B=  34 S=   46 C=   415 Q=   138
N=[RONNY HELLO         ]
@
```

The values are the same as on real SINTRAN III. One difference: after the typed line sintranx sends back a CR but no
LF, so `A=` starts on the line of `RONNY HELLO` (test 138).

## Monitor calls from PLANC

This 12-line program, `MCALL500:PLNC`, writes two characters with monitor calls, once by the
call's name and once by its number:

```
MODULE mcall
INTEGER ARRAY : stack(0:300)
INTEGER : dev, ch
PROGRAM : main
INISTACK stack
1 =: dev
77 =: ch
MONITOR_CALL('OutByte', dev, ch)
67 =: ch
MONITOR_CALL(2B, dev, ch)
ENDROUTINE
ENDMODULE
```

The compiler needs the file `MON-CALL-NAMES-A:DATA` in SYSTEM to know the call names. The test
root does not have it; it is on the floppy `210913A00-XX-01D`, with `MON-CALL-LIB-A00:NRF`. The
linker needs `MON-CALL-LIB-A00`, which the test root has.

```
@ND PLANC-500-G00
*COMPILE MCALL500,"MCALL500:LIST","MCALL500"
     13 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
@ND LINKER-B01
NDL(ADV): OPEN-DOMAIN "MCALL500"
NDL(ADV): LOAD MCALL500
Program:........127B P01   Data:..........2300B D01
NDL(ADV): LOAD MON-CALL-LIB-A00
Program:.......4162B P01   Data:..........4014B D01
NDL(ADV): CLOSE
NDL(ADV): PLANC Auto Job  -  Link/load part.
NDL(ADV): SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY
PLANC-LIB-F00
NDL(ADV): EXIT
@ND MCALL500
MC
@
```

`M` is character 77 and `C` is 67. Not compared with real SINTRAN III.

**Test 116. PLANC-500 monitor calls.** Copy `MON-CALL-NAMES-A:DATA` from the floppy
`210913A00-XX-01D` into SYSTEM and put the program above in `MCALL500:PLNC`. Compile and link it
as shown. Type `ND MCALL500`: you should see `MC` and `@`.

## A bigger example: two routines and a loop

The same program as on the [PLANC-100-C page](PLANC-100-C.md), with the first line
`MODULE appq5`, in a file `APPQ5:PLNC`. Set up the compiler as above first.

```
@ND PLANC-500
*COMPILE APPQ5:PLNC,0,"APPQ5-O:NRF"
     29 LINES COMPILED.       0 DIAGNOSTICS.
*EXIT
@ND LINKER-B01
NDL: SET-ADVANCED-MODE
NDL(ADV): OPEN-DOMAIN "APPQ5-L"
NDL(ADV): LOAD APPQ5-O
Program:........517B P01   Data:..........1754B D01
NDL(ADV): LOAD (SYSTEM)PLANC-LIB
PLANC-LIB-F00
Program:.......3350B P01   Data:..........2054B D01
NDL(ADV): LIST-ENTRIES
Entry selection (Undefined,Defined,All): UNDEFINED
Undefined entries: None
NDL(ADV): EXIT
@ND APPQ5-L
N=1 SQ=1
N=2 SQ=4
N=3 SQ=9
N=4 SQ=16
N=5 SQ=25
SUM=385
@
```

Not compared with real SINTRAN III.
