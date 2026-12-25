# OEA-AREAS-A00 - administration of user areas

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** ND-211070 version A00. No manual for it was found. The texts are in Norwegian.

**What it is for:** looking after user areas ("bruksområder"): their directory, owner, pages given and used.

**Status in sintranx:** it starts and shows its menu and an empty list. Not compared with real SINTRAN III.

## Where it is

`(ND-OPERATIONS)OEA-AREAS-A00:PROG` in the test root. It is one of the ND operator tools (programs
`OEA`, `OEC`, `OES` and `OEV` in ND-OPERATIONS).

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(ND-OPERATIONS)OEA-AREAS-A00`. Wait until the screen is drawn
before you press a key: it takes some seconds. The screen shows:

```
OEA:    Rediger     Statistikk     Slutt
Bruksomr}de      Katalog      P Sist brukt Frem Venn Eier Tildelt Brukt Maks Ind
────────────────────────────────}r─mn─da────────────────────────────────────────
   Bruksomr}de : SYSTEM
```

How the menu is worked (arrow keys or first letters) is not known.

## What does not work yet

- ESCAPE does not leave the program; the screen stays as it is.
- The list of areas is empty. Whether real SINTRAN III lists areas here is not known yet.
- The line under the column names has the letters `}r`, `mn` and `da` in it.
- The menu words are Rediger, Statistikk, Slutt (edit, statistics, quit). Norwegian letters show
  as `}` and so on, see the [MASTERMIND-48-NO page](MASTERMIND-48-NO.md).
- As a user other than SYSTEM it was seen to show a "BEKLAGER" ("sorry") box: you must be SYSTEM unless you
  log in through the user environment.
