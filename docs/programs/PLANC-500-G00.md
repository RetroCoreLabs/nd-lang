# PLANC-500-G00 - the PLANC compiler for the ND-500

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** PLANC Reference Manual, ND-60.117.5 EN (the language). NDInsight also has a working
guide, Developer/ND500/PLANC-500-COMPILER-GUIDE.md.

**What it is for (from the manual):** it compiles PLANC programs for the ND-500 into NRF object
files. The ND Linker ([LINKER-B01](LINKER-B01.md)) makes them into a domain, the ND-500's form of
a program, which you start with `ND <domain>`.

**Status in sintranx:** every line of the compile, link and run below is the same as on real
SINTRAN III (lane 2), from the application lane's transcript in `~/app-keep/l2cg` (WSL). One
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
answers `NAME ALREADY USED ON REENTRANT SUBSYSTEM`; on lane 2's fresh machine the line printed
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
