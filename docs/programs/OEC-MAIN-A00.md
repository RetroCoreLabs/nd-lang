# OEC-MAIN-A00 - configuration overview

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** ND-211071 version A00 (1987-03-01). No manual for it was found. The texts are in Norwegian.

**What it is for:** showing how the machine is set up: hardware (CPU, memory, discs, terminals, communication) and the kernel.

**Status in sintranx:** it starts and shows its menu and the date and time. Not compared with real SINTRAN III.

## Where it is

`(ND-OPERATIONS)OEC-MAIN-A00:PROG` in the test root. It is one of the ND operator tools (programs
`OEA`, `OEC`, `OES` and `OEV` in ND-OPERATIONS).

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(ND-OPERATIONS)OEC-MAIN-A00`. Wait until the screen is drawn
before you press a key: it takes some seconds. The screen shows:

```
OEC:  Maskinvare    Kjerne    Slutt                          1996-12-25 07:05:51
      CPU    Hukommelse    Disk    Terminaler    Kommunikasjon
     KONFIGURASJONSOVERSIKT         Versjon : A00 - 1987-03-01    ND-211071
Bruker:
```

How the menu is worked (arrow keys or first letters) is not known.

## What does not work yet

- ESCAPE does not leave the program; the screen stays as it is.
- No part of the overview has been opened. The menu words are Maskinvare, Kjerne, Slutt
  (hardware, kernel, quit); the date and time are the machine's.
- As a user other than SYSTEM it was seen to show a "BEKLAGER" ("sorry") box, as OEA-AREAS-A00 does.
