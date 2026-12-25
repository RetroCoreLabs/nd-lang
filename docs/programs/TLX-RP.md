# TLX-RP - NOTIS-RP Report Production for the telex system, version B02

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-63.013.5 SW, the NOTIS-RG reference handbook (in Swedish). Chapter 2 tells you how
to produce reports with NOTIS-RP. The handbook describes the C version; this program is version
B02. How far the handbook fits B02 is NOT VALIDATED.

**What it is for:** NOTIS-RP produces a report from a report definition that was made in NOTIS-RG
and kept in a report library. This copy is the one installed for the telex system. It calls itself
`NOTIS-RP Report Production  --  ND-100 version B02 -- 1985-06-20`.

**Status in sintranx:** the install runs and the program starts. It asks its first two questions.
No report has been produced. Not compared with real SINTRAN III.

## Where it is

It is not in the test root ready to run. It is installed from the floppy `10732B01-EN-01D`. The
install mode file makes the reentrant program `TLX-RP` from `TLX-RP0` and `TLX-RP1` on that floppy.

## Install

Put the floppy in FLOPPY-DISC-1 unit 0, then as SYSTEM:

```
@ENTER-DIRECTORY ,FLOPPY-DISC-1,0
@MODE (10732B01-EN-01D:FLOPPY-USER)DUMP-RP-TLX-B00:MODE,,,
```

The mode file prints `INSTALL REPORT PRODUCTION PROGRAM FOR TELEX SYSTEM.` and ends with:

```
@DUMP-PROGRAM-REENTRANT TLX-RP (10732B:FLOPPY-USER)TLX-RP0 TLXRP0
@SCHEDULE 503B
@LOAD-REENTRANT-SEGMENT        (10732:FL-US)TLX-RP1 TLXRP1
@
```

`LIST-REENTRANT` then shows `TLX-RP` on segment 213B.

## Use

The program asks for the report library, then the report name:

```
@TLX-RP
NOTIS-RP Report Production  --  ND-100 version B02 -- 1985-06-20
Report library : (10732B01-EN-01D:FLOPPY-USER)TELEX--B00
Report name    :
```

A RETURN with no answer at `Report library :` ends the program and goes back to `@`. So does a
RETURN at `Report name    :`.

The handbook says the answers can also be given on the command line, separated by commas:
`@NOTIS-RP library,report,...` (here `@TLX-RP ...`).

## What does not work yet

- **The install's first steps fail.** The mode file wants to copy the report library
  `TELEX--B00:RPRT` and the file `TLX-COST-:TEXT` to the user `TLX-STORAGE`. The test root has no
  such user, so each of those lines answers `NO SUCH USER NAME IN MAIN DIRECTORY`. The rest of the
  install runs.
- **No report has been produced.** The report names in the library are not known, and there is no
  telex data for a report to read.
- The silent lane once gave the library on the command line
  (`@TLX-RP (10732B01-EN-01D:FLOPPY-USER)TELEX--B00:RPRT`) and got
  `Library file not found ... Not read and common access`. Whether real SINTRAN gives the same is
  NOT VALIDATED. That run was not repeated for this page.
