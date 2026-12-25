# OEV-VERIF-A00 - verification of the file system

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** ND-211073 version A00 (1987-03-01). No manual for it was found. The texts are in Norwegian.

**What it is for:** checking the file system: it asks for a directory to verify ("Velg en katalog for verifisering").

**Status in sintranx:** it starts and shows its menu. Not compared with real SINTRAN III.

## Where it is

`(ND-OPERATIONS)OEV-VERIF-A00:PROG` in the test root. It is one of the ND operator tools (programs
`OEA`, `OEC`, `OES` and `OEV` in ND-OPERATIONS).

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(ND-OPERATIONS)OEV-VERIF-A00`. Wait until the screen is drawn
before you press a key: it takes some seconds. The screen shows:

```
OEV:  Velg   Slutt
      Velg en katalog for verifisering
    VERIFIKASJON AV FILSYSTEMET   Versjon : A00 - 1987-03-01       ND-211073
                                                         Bruksomr}de : SYSTEM
```

How the menu is worked (arrow keys or first letters) is not known.

## What does not work yet

- ESCAPE does not leave the program; the screen stays as it is.
- No directory has been verified. The menu words are Velg, Slutt (choose, quit).
