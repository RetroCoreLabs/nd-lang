# MACMAN - a Pac-Man style game (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game; the banner says "ND 10.....i samarbeid med Witold Sitek presenterer: MAC:MAN". The texts are in Norwegian.

**Status in sintranx:** both versions start and show the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)MACMAN-48-NO:PROG`, `(GAMES)MACMAN-32-NO:PROG` in the test root. The two versions show the same first screens.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)MACMAN-48-NO` (or `-32-NO`). It draws `MAC:MAN` in large letters and asks `Skriv navnet ditt , avslutt ved } trykke <CR>...`.

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- The copy in NO-GA is reported not to start (NOT VALIDATED); use the one in GAMES.
- A game has not been played.
