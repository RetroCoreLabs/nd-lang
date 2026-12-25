# INVADERS - a Space Invaders style game

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** by its name, a Space Invaders game. NOT VALIDATED: nothing on the screen says so.

**Status in sintranx:** it starts and shows only one line. Not compared with real SINTRAN III.

## Where it is

`(GAMES)INVADERS:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)INVADERS`. The top line shows
` @ @ @ @ @ @` and nothing else happens. A space did not change the screen. ESCAPE leaves the game
(`USER BREAK AT ...`).

## What does not work yet

- Only the row of `@` shows. What the game should show next, and which keys it reads, are not
  known.
