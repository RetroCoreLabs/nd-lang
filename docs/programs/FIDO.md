# FIDO - "a morally uplifting game about the realities of life" (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game by Jan Bech (1983); its banner calls it "Et moralskt oppbyggende spill om livets realiteter". The texts are in Norwegian.

**Status in sintranx:** both versions start and show the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)FIDO-48-NO:PROG`, `(GAMES)FIDO-32-NO:PROG` in the test root. The two versions show the same first screens.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)FIDO-48-NO` (or `-32-NO`). It draws `FIDO` in large letters, prints `(C) Jan Bech 83` and asks `\nsker du  instruksjoner (J/N)` ("Do you want instructions?").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- A game has not been played.
