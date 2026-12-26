# FIL-EXTR-2232B - copy records from one file to another

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** not found. The program calls itself `NORD FILE EXTRACT UTILITY COMMAND, VER. 25 OCT 78`.

**What it is for:** reads the records of a sequential file and writes them to another file or to the
terminal. The four questions it asks (input file, output file, extract specifications, output record
layout specifications) are the same as the questions described in the HELP text of FILE-HANDLER-C00,
a later program of the same kind. Only empty answers to the last three were tried.

**Status in sintranx:** with empty answers to the last three questions it copies a whole text file to
the terminal and ends with `*** JOB COMPLETED ***`. Extract and layout specifications were not tried.
Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)FIL-EXTR-2232B:PROG` in the test root (md5 a2497ff58a27bf51d0b1eed58a735457).

## Start it

As SYSTEM, type `FIL-EXTR-2232B`. You see:

```
- NORD FILE EXTRACT UTILITY COMMAND,   VER. 25 OCT 78 -
INPUT FILE:
```

## Commands that were run

| At | You type | You see |
|---|---|---|
| `INPUT FILE:` | `AIP-RESOLVER:SYMB` | `OUTPUT FILE:` |
| `OUTPUT FILE:` | RETURN | `EXTRACT SPECIFICATIONS:` |
| `EXTRACT SPECIFICATIONS:` | RETURN | `OUTPUT RECORD LAYOUT SPECIFICATIONS:` |
| `OUTPUT RECORD LAYOUT SPECIFICATIONS:` | RETURN | the 15 lines of the file, then `INPUT RECORDS:    15,  OUTPUT RECORDS:    15`, `*** JOB COMPLETED ***` and `@` |

The input file used was `(SYSTEM)AIP-RESOLVER:SYMB` from the test root (md5 238be2d4ce3df17e4992c6bd2f05307e),
a text file of 15 lines.

## What does not work yet

- Not tried: an output file, any extract specification, any record layout specification.
