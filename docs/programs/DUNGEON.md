# DUNGEON - the Dungeon adventure game

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known. The game says on-line information is given by its commands `HELP` and
`INFO`.

**What it is for:** the text adventure Dungeon. The program says it was created at the MIT
Laboratory for Computer Science by Tim Anderson, Marc Blank, Bruce Daniels and Dave Lebling,
translated from MDL into FORTRAN IV, and put on ND computers by a student at NTH.

**Status in sintranx:** in most runs today the game does not start a play. As SYSTEM and as GAMES, after the
introduction it prints `"You shall not pass."` and `As he grabs you by the neck all grows dim about
you.`, then ends at `@`. As SYSTEM it also prints `Some error with (GAMES)DUNGEON:LOG...` and
`NOT WRITE AND APPEND ACCESS`. In two runs it went on to wait for input instead; what it showed
then was not kept. The cause is not known. The `DUNGEON:LOG` rights in the test root are the same
as on the disc image it was copied from (public read and write but not append, friend read,
owner all). Whether SYSTEM gets more than the public rights on real SINTRAN III was not checked. The play below was seen in an earlier run
and has not been seen since. Not compared with real SINTRAN III.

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
