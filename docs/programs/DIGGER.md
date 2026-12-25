# DIGGER - a digging game (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game; the texts are in Norwegian. How it is played is not known.

**Status in sintranx:** both versions start and show the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)DIGGER-48-NO:PROG`, `(GAMES)DIGGER-32-NO:PROG` in the test root. The two versions show the same first screens.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)DIGGER-48-NO` (or `-32-NO`). It asks `Skriv navnet ditt , avslutt ved } trykke <CR>...` ("Type your name, end with RETURN").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- A game has not been played.
