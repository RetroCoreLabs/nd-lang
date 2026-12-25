# DUNGEON - the Dungeon adventure game

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known. The game says on-line information is given by its commands `HELP` and
`INFO`.

**What it is for:** the text adventure Dungeon. The program says it was created at the MIT
Laboratory for Computer Science by Tim Anderson, Marc Blank, Bruce Daniels and Dave Lebling,
translated from MDL into FORTRAN IV, and put on ND computers by a student at NTH.

**Status in sintranx:** starts and answers moves. Only a few moves were tried. Not compared with
real SINTRAN III.

## Where it is

In the test root as `(GAMES)DUNGEON:PROG`.

## Play

Type `(GAMES)DUNGEON`. It prints its introduction and the prompt `>`. Commands are words, for
example `LOOK`, `OPEN MAILBOX`, `READ LEAFLET`, `INVENTORY`. After those four:

```
>INVENTORY
You are carrying:
  A leaflet.
>
```

ESCAPE leaves the game.

## Things to know

- Type each command slowly, one key at a time, when typing from a script. Keys sent all at once
  can be lost (a sintranx fault being worked on).
