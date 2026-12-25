# BONDESJAKK - noughts and crosses (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** "bondesjakk" is the Norwegian name for noughts and crosses (tic-tac-toe).

**Status in sintranx:** it starts and asks the first question. Not played. Not compared with real
SINTRAN III.

## Where it is

`(NO-GA)BONDESJAKK:PROG` in the test root.

## Start it

As GAMES (or SYSTEM), type `SET-TERMINAL-TYPE ,93`, then `(NO-GA)BONDESJAKK`. It asks
`Velkommen til bondesjakk! Kan du reglene?` ("Welcome to noughts and crosses! Do you know the
rules?"). ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- A game has not been played.
