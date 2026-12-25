# TRON - a game after the film Tron (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game from "STUDIO-54" after the film Tron: "pretend you are a program and fight for your priority, disc space and access". The texts are in Norwegian.

**Status in sintranx:** it starts and shows the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)TRON-32-NO:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)TRON-32-NO`. It draws `TRON` in large letters and asks `Hva |nsker du ? ( Svar H for hjelp eller S for spill )` ("What do you want? H for help, S to play").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- `(GAMES)TRON-48-NO:PROG` is in the test root too, but was not tried.
- A game has not been played.
