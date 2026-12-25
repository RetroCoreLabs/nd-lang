# OES-MAIN-A00 - system status

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** ND-211069 version A00 (1987-03-01). No manual for it was found. The texts are in Norwegian.

**What it is for:** showing the state of the system: an overview, terminals, batch processors, printers and servers.

**Status in sintranx:** it starts and shows its menu. Not compared with real SINTRAN III.

## Where it is

`(ND-OPERATIONS)OES-MAIN-A00:PROG` in the test root. It is one of the ND operator tools (programs
`OEA`, `OEC`, `OES` and `OEV` in ND-OPERATIONS).

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(ND-OPERATIONS)OES-MAIN-A00`. Wait until the screen is drawn
before you press a key: it takes some seconds. The screen shows:

```
OES :  Oversikt   Terminaler   Sats. prosessorer   Skrivere   Servere   Slutt
    SYSTEMSTATUS                  Versjon : A00 - 1987-03-01        ND211069
    Bruksomr}de : SYSTEM
```

How the menu is worked (arrow keys or first letters) is not known.

## What does not work yet

- ESCAPE does not leave the program; the screen stays as it is.
- No overview has been opened. The menu words are Oversikt, Terminaler, Sats. prosessorer,
  Skrivere, Servere, Slutt (overview, terminals, batch processors, printers, servers, quit).
