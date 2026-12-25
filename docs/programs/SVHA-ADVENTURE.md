# SVHA-ADVENTURE - the cave adventure game, NORD version

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none known.

**What it is for:** the text adventure game. The program says it is based on the ADVENTURE by Don
Woods and Willie Crowther, later expanded, and reprogrammed for NORD computers in NORD-FORTRAN 77
by Svein Hansen.

**Status in sintranx:** starts and answers moves. Only a few moves were tried. Not compared with
real SINTRAN III.

## Where it is

In the test root as `(GAMES)SVHA-ADVENTURE:PROG`.

## Play

Type `(GAMES)SVHA-ADVENTURE`. It prints a long introduction, then:

```
Welcome to Adventure!!  Would you like instructions?
```

Answer `NO` (a plain RETURN gives `Please answer the question.`). Then type commands as words:

```
NO
OK
You are standing at the end of a road before a small brick building.
Around you is a forest. A small stream flows out of the building and
down a gully.
INVENTORY
You're not carrying anything.
EAST
You are inside a building, a well house for a large spring.
There is a set of keys here.
There is a shiny brass lamp nearby.
There is food here.
```

`LOOK` repeats the long description of the place. ESCAPE leaves the game.

## Things to know

- Type each command slowly, one key at a time, when typing from a script. Keys sent all at once
  can be lost (a sintranx fault being worked on).
