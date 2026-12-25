# DRAW0-B04 - NOTIS-DRAW, the drawing program

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Product:** NOTIS-DRAW, ND-211016 version B04. No manual for this program was found.

**What it is for:** drawing pictures (lines, arrows, text, boxes, circles, curves) as part of the
NOTIS office system.

**Status in sintranx:** it starts and shows its menu. Not used past the menu. Not compared with
real SINTRAN III.

## Where it is

`(NOTIS)DRAW0-B04:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(NOTIS)DRAW0-B04`. After some seconds the screen
shows:

```
DRAW: Draw  Library  Manipulate  Pen  Font  Archive  View  Services  NOTIS
      Lines  Arrow  Text  Box  Frame  Ring  Curve  Wedge  Mesh
 ND-211016 B04   NOTIS-DRAW
```

with a status line at the bottom:
`Simpl Uprig   20  Horiz Left  Solid Singl Black Narr==   A4/Port`.

## What does not work yet

- ESCAPE did not leave the program; the menu stayed on the screen.
- Nothing past the menu has been tried.
