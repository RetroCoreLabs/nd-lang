# ADVENTURE-RAW - build the cave adventure's tables

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none. The FORTRAN and assembler source is on user ADV-ENG in the test root
(`ADV-HOVED:SYMB`, `ADV-INIT:SYMB`, `ADV-SUBR:SYMB` and others); `ADV-BUILD:MODE` compiles and links them
into `ADVENTURE-RAW:PROG`.

**What it is for:** the first step of setting up the cave adventure. It reads the text database
`ADV-DATA:SYMB` into the program's tables, prints how full the tables are, and ends. Its last line asks
for the core image to be saved; the played game is then started from that saved image. The game itself
is on the page [SVHA-ADVENTURE](SVHA-ADVENTURE.md).

**Status in sintranx:** reads the whole database and prints the table summary. Saving the core image
was not tried. Not compared with real SINTRAN III.

## Where it is

`(ADV-ENG)ADVENTURE-RAW:PROG` in the test root (md5 2d4592b61b43adc53a563667c336383a); the database is
`(ADV-ENG)ADV-DATA:SYMB` (md5 cad86b8461a944ef7d223b96f08b7212).

## Start it

As SYSTEM, type `(ADV-ENG)ADVENTURE-RAW`. It prints only `?`: that is the question for the database
file name (source `ADV-INIT:SYMB`).

## Commands that were run

| At | You type | You see |
|---|---|---|
| `?` | `(ADV-ENG)ADV-DATA:SYMB` | nothing more; the program waits |
| (no prompt) | `KEY` | nothing (not echoed). The source reads this as `XORKEY`, a 6-letter key. |
| (no prompt) | `WIZARD` | nothing (not echoed). The source reads this as the `MAGIC` word. |
| (no prompt) | `1` | after the database is read: `Table space used:` and the ten lines below, `Initialization finished!`, `Be sure to save your core image...` and `@` |

```
 11607 of 11700 words of messages
   870 of   900 travel options
   333 of   400 vocabulary words
   184 of   200 locations
    74 of   100 objects
    36 of    40 action verbs
   245 of   250 RTEXT messages
    11 of    13 class messages
    11 of    20 hints
    37 of    50 magic messages
```

What the key, the magic word and the number are used for in the game was not looked at; the values
above were chosen only to get through the start.

## If a wrong answer is given

- The short name `ADV-DATA:SYMB` while logged in as SYSTEM gives `NO SUCH FILE NAME` and `@`: the file
  is on ADV-ENG.
- A word where the number is read (the third line after the file name) gives
  `Adventure error number 000412 (reserved for charlatans) at address 023122` and `*** Game aborted ***`.
  The text comes from the program's own error routine `ADV-8ERR:SYMB`, which prints every FORTRAN
  run-time error that way.

## Saving the core image

The source does not name the SINTRAN command for it. `ADV-SUBR:SYMB` only prints the reminder before
the program exits, and notes that on some systems the core image is lost once the program exits.
`ADV-HOVED:SYMB` shows that a restarted image picks the game up again where it stopped.

In sintranx, `DUMP "ADV-CORE" 0 0` typed straight after the build answers `DUMP: not in sintranx yet`, and no
file `ADV-CORE` is made. The start and restart addresses `0 0` were not checked for this program.

## What does not work yet

- The core image cannot be saved: the SINTRAN command DUMP is not in sintranx yet. So the game cannot be
  started from this build.
