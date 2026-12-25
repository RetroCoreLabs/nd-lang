# NODAL-ND - the NODAL language, from the MIKAEL-5 floppy

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** no NODAL manual has been found. The SINTRAN III Users Guide (ND-60.050.06) has a short
NODAL section and gives no ND number for it.

**What it is for:** NODAL is a language you type and run straight away, line by line. The Users
Guide calls it "an interpreting, higher-level, interactive language especially suited for process
control applications".

**Status in sintranx:** it starts from the floppy and `SET` and `TYPE` work. The NODAL command that
leaves it is not known yet; ESCAPE stops it. Not compared with real SINTRAN III.

## Where it is

`(MIKAEL-5:DNF)NODAL-ND:PROG` on the floppy with volume name MIKAEL-5. It is not in the test root.
Put the floppy in and enter it first, as the [FLOPPY page](FLOPPY.md) says.

## Use

```
@ENTER-DIRECTORY ,FLOPPY-DISC-1,0
@(MIKAEL-5:DNF)NODAL-ND

WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK

NODAL-TSS 3.4

>SET A=5
>TYPE A
     5
>TYPE 2+3*A
    17
>
```

Press ESCAPE to stop it:

```
USER BREAK AT   60322B
@RELEASE-DIRECTORY MIKAEL-5
@
```

## The warning at the start

The SINTRAN III System Supervisor manual (ND-30.003.007), error 200 and comment 27, says this
message "can be ignored as it is just a warning". SINTRAN prints it when it finds the old 1-bank
format in a :PROG file, and loading the program again removes it. Whether real SINTRAN III prints
it for this file is not known.

## Other files on the floppy

The floppy also holds `USERS-GUIDE-MJ:TEXT` and the sources of a few games: `STAR-TREKK-ND`,
`REAKTOR-CC`, `LOST-DUTCHMAN-CC`, `DUKEDOM-CC` (with `DUKEDOM-CC:DATA`), `STREETS-OF-CC`,
`STAR-LANES-CC`, `DELFI-3-EAO`, `TANK-BATTLE-ERIC` and `CUBE-MD`, all `:SYMB`. None of these was
run here.

## What does not work yet

- The NODAL command that leaves the program is not known. `EXIT` typed after the ESCAPE is taken
  as a SINTRAN command and gives `NO SUCH FILE NAME`.
- The start warning has not been compared with real SINTRAN III.
