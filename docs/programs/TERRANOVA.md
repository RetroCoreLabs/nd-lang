# TERRANOVA - a battle game (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game; it begins "ADVARSEL....Du nærmer deg nå kampsone" ("Warning: you are entering a combat zone"). The texts are in Norwegian.

**Status in sintranx:** both versions start and show the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)TERRANOVA-48-NO:PROG`, `(GAMES)TERRANOVA-32-NO:PROG` in the test root. The two versions show the same first screens.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)TERRANOVA-48-NO` (or `-32-NO`). It draws `TERRA NOVA` in large letters and asks `Kan du reglene...?  (J/N)` ("Do you know the rules?").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- A game has not been played.
