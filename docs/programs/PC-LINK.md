# PC-LINK - file transfer between the ND-100 and a PC

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** "PC-LINK for the ND-100 and ND-500 computers", ND-210561.A1 (1987-02). The library list
gives the PDF as ND-210563-A1-EN. Not read for this page. "ND/PC-Link, User Manual" (ND-60.189.01) is
listed as not available.

**What it is for:** sends text and binary files from the ND-100 to a PC and back, over the terminal
line. A PC-side program is needed for a real transfer.

**Status in sintranx:** starts, shows its menu, HELP works, and option 0 leaves it. No file was sent
or received: there is no PC end. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)PC-LINK:PROG` in the test root (md5 798ec7a8be702be53b39388ea97666fe).

## Start it

As SYSTEM, type `PC-LINK`. You see `This is ND-100 PC-LINK` and the menu:

```
  1  Help
  2  Send TEXT file to PC
  3  Send BYTE file to PC
  4  Receive TEXT file from PC
  5  Receive BYTE file from PC
  0  Exit PC-LINK
Enter option number:
```

The answer is one key; no RETURN is needed.

## Commands that were run

| You type | You see |
|---|---|
| `1` | the help text: text files are handled by options 2 and 4, binary (BYTE) files by 3 and 5; text transfers remove the parity bit; SHIFT+F10 cancels a transfer; F9 and F10 may be used instead of 1 and 0. Then `Press any key to exit help`. |
| any key, at `Press any key to exit help` | the menu again |
| a key that is not 0 to 5 | `Bad choice, press 1, 2, 3, 4, 5 or 0 :` |
| `0` | `Goodbye from ND-100 PC-LINK` and `@` |

## What does not work yet

- Options 2 to 5 were not tried: they need a PC running the other end of PC-LINK.
- Before each menu and message the window shows the letters `MJ`; what the program means by them is not known.
