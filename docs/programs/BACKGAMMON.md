# BACKGAMMON - backgammon against the machine (Norwegian)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found.

**What it is for:** a game of backgammon against the computer. The texts are in Norwegian.

**Status in sintranx:** it starts, throws the dice and draws the board. The board has a stray
`#6` on every line (see below). No move of your own has been tried. Not compared with real
SINTRAN III.

## Where it is

`(NO-GA)BACKGAMMON:PROG` in the test root.

## Start it

As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(NO-GA)BACKGAMMON`.

Who starts is decided by the dice, so the first lines change from game to game:
- When the machine starts, it prints its throw (`Mine kast er 2 og 6`) and its moves
  (`MITT TREKK ER FRA A til C`), draws the board and asks `Trykk RETURN?` (press RETURN).
- When you start, it prints your throw (`Ditt kast er ...`) and asks `Ditt trekk ?` (your move).

The board has the points A to L along the bottom and M to X along the top, with `BAR` on the
right. The pieces are `H` and `S`.

ESCAPE leaves the game (`USER BREAK AT ...`).

## What does not work yet

- **Every board line starts with `#6`.** The program sends the bytes ESC `#` `6` before each
  board line, and the drawn terminal window shows the `#6` as text (both the window's screen
  text and a picture of the window show it). In the DEC VT100 code set, ESC `#`
  `6` means a double-width line; whether the game meant that, and what a real TDV 2200 does with
  it, is NOT VALIDATED. Whether the game has a setting
  for the terminal type is not known.
- The top lines are cut: the first letters of the throw and move lines are missing (`ine kast
  er 3 og 5`, `TT TREKK ER FRA A til D`), and `ITI` stands alone at the right edge.
- How to type a move, and playing a whole game, have not been tried.
