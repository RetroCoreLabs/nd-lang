# SKATTEJAKT - a treasure hunt adventure (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** an adventure game in Norwegian, with dwarves, dragons, trolls and a princess.

**Status in sintranx:** it starts and shows the first question. Not played further. Not compared
with real SINTRAN III.

## Where it is

`(GAMES)SKATTEJAKT:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(GAMES)SKATTEJAKT`. It shows `* * N Y H E T * *`, a short text, and asks `Velkommen til Skattejakt!!  \nsker du } se reglene?` ("Do you want to see the rules?").

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- Norwegian letters show as `}`, `\`, `]`, `{` and `|` (for example `{rmer` for nærmer). See the
  [MASTERMIND-48-NO page](MASTERMIND-48-NO.md): the window does not use the Norwegian set.
- A game has not been played.
