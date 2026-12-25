# STAR-TREK - the Page-STAR-TREK game, version 2.0

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** none found. The program calls itself `Page-STAR-TREK Version No 2.0 -- 17 MAY 81.`

**What it is for:** a game. You command the ENTERPRISE and must destroy the Klingon cruisers
before time runs out.

**Status in sintranx:** it starts, asks its questions, and a game can be played and won with the
phasers. Not compared with real SINTRAN III.

## Where it is

`(GAMES)STAR-TREK:PROG` in the test root. It also needs a terminal description file for the
terminal type you choose. The test root has only `DDB999-G02:VTM`, so copy `DDB006:VTM` (DEC
VT100) from the floppy `GRAFS-2` into GAMES as `DDB006.VTM`, in your own copy of the root.

## Play

Log in as GAMES (empty password), then:

```
@STAR-TREK
NO SUCH FILE NAME
...a list of terminal types, 0 to 117...
What is your terminal type? 6
Page-STAR-TREK Version No 2.0 -- 17 MAY 81.
Do you want to load your battle record? N
Your rating is      500.0 Your rank is Ensign
What size galaxy do you want to defend? (1 TO 7) 1
```

- Answer `N` and `1` with **one key, no RETURN** first; then press RETURN after the `1`.
- The orders come (here: 1 Klingon Battle Cruiser). Press RETURN once more; then the quadrant map with `E` (you), `K`
  (Klingon), `B` and `*`, and the prompt `COMMAND :`.
- Commands are read **one key at a time**. Press `P` (phasers): you see
  `Phasers locked on target(s).  Energy available = ...` and `Number of units to fire?`. Type
  `500` and RETURN. You see `Hits on Klingon: ...`. When the Klingon has no energy left:
  `KLINGON AT 7,4 DESTROYED! *** NO KLINGONS LEFT! ***`.
- `SR` shows the short-range scan.

The game is random, so the map, the hits and the number of shots needed change from game to game.

## What does not work yet

- **`NO SUCH FILE NAME` at the start.** The game looks for a description of the terminal type
  sintranx uses (93), and there is no `DDB093:VTM`, in the test root or on `GRAFS-2`. Choosing
  type 6 gets past it.
- `HELP` at `COMMAND :` does not list the commands. Which keys the game takes, apart from `P` and
  `SR`, is not known.
- Typing a whole word fast (`PH` and RETURN at once) can lose the second key: `H` went into the
  next question. Type one key, wait for the answer.
- Only phasers and the short-range scan were tried. Saving the battle record was not tried.
