# NDP-COMPILER-E - the NDP Table Compiler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** "ND Dialogue Processor (NDP) and NDP Compiler for ND-110/500(0)", ND-895099.01 (1988-12),
listed in the ND library. The installation description ND-895099-S01-EN is in NDInsight. Neither was
read for this page.

**What it is for:** compiles dialogue table definitions for the ND Dialogue Processor (NDP), part of
the User Environment.

**Status in sintranx:** starts, HELP lists its commands, `STATISTICS ON` is taken, and `EXIT`
leaves it. No table was compiled: there is no definition file to give it. Not compared with real
SINTRAN III.

## Where it is

`(USER-ENVIRONMENT)NDP-COMPILER-E:PROG` in the test root (md5 c1952f10921d70aea994b88180fa7395).

## Start it

As SYSTEM, type `(USER-ENVIRONMENT)NDP-COMPILER-E`. The screen clears and shows
`NDP Table Compiler - Version 5.3 AUGUST 1, 1986`, then the prompt `NDP:`.

## Commands that were run

| You type | You see |
|---|---|
| `HELP` | `COMPILE <definition file>,<table name>,<output file>`, `FORMSFILE <forms file>`, `UEPOST <postbox>`, `XITPROG <exit program>`, `STATISTICS ON/OFF`, `SEPARATE-DATA ON/OFF`, `TABINIT-FORMAT <address>`, `HELP`, `EXIT`, then `NDP:` |
| `STATISTICS ON` | `NDP:` again, with no message |
| `EXIT` | `Exit NDP Compiler`, `Time used is 0 seconds CPU out of 8 seconds`, then `@` |

## What does not work yet

- `COMPILE` was not tried: no NDP definition file is in the test root that this lane knows of.
- The CPU and elapsed time in the `EXIT` line were not checked against a real machine.
