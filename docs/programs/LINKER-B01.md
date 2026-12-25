# LINKER-B01 - the ND Linker for ND-500 programs

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND Linker User Guide and Reference Manual, ND-860289-2-EN.

**What it is for (from the manual):** the ND Linker loads ND-500 object files (NRF) and their
libraries into a domain, the program form the ND-500 runs. Its prompt is `NDL:`.

**Status in sintranx:** every line below is the same as on real SINTRAN III (lane 2), from the
application lane's transcript in `~/app-keep/l2cg` (WSL).

## Where it is

`(SYSTEM)LINKER-B01:DOM` with `LINKER-B01:INIT` and `LINKER-B01:HELP` in the test root.

## Link the PLANC-500 program

After [PLANC-500-G00](PLANC-500-G00.md) has made HELLO500-O:NRF:

```
@ND LINKER-B01
- ND LINKER, Version B01            10. January   1989  Time:  0:00 -
- NDL entered:                Date: <today>  Time: <now> -
NDL: LINKER:INIT
NDL: SET-ADVANCED-MODE
NDL(ADV): OPEN-DOMAIN "HELLO-L"
NDL(ADV): LOAD HELLO500-O
Program:.........64B P01   Data:..........2354B D01
NDL(ADV): LOAD (SYSTEM)PLANC-LIB
PLANC-LIB-F00
Program:.......1326B P01   Data:..........2354B D01
NDL(ADV): LIST-ENTRIES
Entry selection (Undefined,Defined,All): Undefined
Undefined entries: None
NDL(ADV): EXIT
NDL(ADV): LINKER-AUTO-PLNC:JOB
PLANC Auto Job  -  Link/load part.
NDL(ADV): SPECIAL-LOAD            (SYSTEM)PLANC-LIB    LIBRARY
PLANC-LIB-F00
Program:.......1326B P01   Data:..........2354B D01
NDL(ADV): LINKER-AUTO:JOB
@
```

- The linker runs its start file `LINKER:INIT` itself, which turns on advanced mode.
- `OPEN-DOMAIN "HELLO-L"` makes a new domain; the quotes mean new.
- `LIST-ENTRIES` with `Undefined` should answer `None`: then nothing is missing.
- On `EXIT` the linker runs its own job files before it ends. The domain `HELLO-L:DOM` is then
  there, and `ND HELLO-L` runs it.
- Your typed `Undefined` is shown as `UNDEFINED` after the question.
