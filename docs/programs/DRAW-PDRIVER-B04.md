# DRAW-PDRIVER-B04 - plotting program for graphics metafiles

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** part of NOTIS-DRAW for ND-100, ND-211019 version B04. No manual for this program
was found.

**What it is for:** it calls itself "Plotting program for Computer Graphics Metafiles": it reads a
picture file in the CGM (Computer Graphics Metafile) format and plots it. Which plotters it
supports is not known.

**Status in sintranx:** it starts and asks for the input file. No metafile has been tried. Not
compared with real SINTRAN III.

## Where it is

`(SYSTEM)DRAW-PDRIVER-B04:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(SYSTEM)DRAW-PDRIVER-B04`:

```
Plotting program for Computer Graphics Metafiles
ND-100 version FEBRUARY 16, 1988
Input file name:
```

An empty answer ends the program:

```
Input file name:
AMBIGUOUS FILE NAME
CPU time used: 0 seconds
@
```

## What does not work yet

- Nothing is known to be wrong, but a real metafile has not been tried, so plotting is untested.
