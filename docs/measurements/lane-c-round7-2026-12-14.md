# Lane C, round 7 (2026-12-14): ndmonlib pins, the start-register question, BACKGAMMON, PED-ENG-J

All lane-2 runs: SINTRAN III VSX/500 L on nd100x (the lane-2 pack, `tools/image/lane2-commands.sh`), nd100x
built from nd100x main with ndmonlib 93c54d6, each run in its own folder under `~/lc7-work`.

## 1. ndmonlib pins

- nd500x 56f5e78 and nd100x 6cf21eb pin ndmonlib 93c54d6 (holds bc5e5bf, BUGS M99: a log-in keeps the
  start-register block, and 255B). Only `external/ndmonlib` was committed; nd100x's `external/nd500x` holds
  another session's changes and was not moved. ctest Debug and Release: nd500x 106 of 106, nd100x 134 of 134.

## 2. Question 10 on the test-system plan page

Added to `docs/measurements/test-system-layout-2026-12-13.md`: whether sintranx keeps each terminal's
start-register block between its starts, as a real pack does. Only COS-FAU-VSX-E03's stack-overflow address
depends on it.

## 3. BACKGAMMON: the 32-bit floating point unit

- Lane 2 with a level-14 breakpoint (DAP, `PIL == 14 && PVL == 1`, at 072177B, the instruction after
  `TRA IIC` that follows the level-14 `WAIT` at 072174B): between the program's start at 124631B and the error,
  the only internal interrupts from level 1 are page faults (IIC 3) and the monitor call that prints the
  error. The program does not stop on an internal interrupt.
- The symbol `ENT14` (072167B in the L07 list) is never reached while SINTRAN runs: level 14 waits at
  072174B and goes on at 072175B. A breakpoint for level 14 belongs at 072175B-072177B on this pack.
- The instruction ring from 124631B to that monitor call (lane 2) and the `--trace` of the same program in the
  nd100x shell follow the same addresses for 2562 instructions. The first difference is `DNZ -20` at 160256B,
  after `LDF ,X 0` at 160255B loaded the constant at 124664B (040017B 116100B 000000B, a 48-bit number, read
  the same on both): the shell gives A 047040B, lane 2 gives A 0. A 0 is then the margin, and the runtime
  prints `BASIC RUN ERROR AT ADDRESS 124662: ZERO OR NEGATIVE MARGIN`.
- The lane-2 machine has `fpp = 32` (tools/image/lane2-lib.sh, the machine of ND5000.ini); the nd100x shell
  has the default 48. Checked: `nd100x --fpp=32 --shell` runs BACKGAMMON into the same error at 124662;
  with 48 it gives the board.
- So BACKGAMMON was built for the 48-bit unit. sintranx (48-bit) is not wrong here; the difference is
  question 6 on the plan page (32-bit or 48-bit floating point). Nothing changed in sintranx.

## 4. PED-ENG-J

- Lane 2 as SYSTEM, with `PED-ENG-J:PROG` and `UE-ERRORS-ENG-A:ERR` from the test root put on the pack (the
  pack has neither; the pack has `DDBTABLES-C11:VTM`, `-D11`, `-E11` and `-G06`): PED-ENG-J prints
  `Available terminal types are:` and the list (2, 3, 6, 53, 80, 83, 90, 93, 100, 103, ...), asking for one.
  It does not print `'DDBTABLES-C :VTM' FILE DOES NOT EXIST` or `MAIN - No such file name`.
  Without `UE-ERRORS-ENG-A:ERR` lane 2 gives `UE-ERRORS-ENG-A:ERR missing, PED terminated`.
- sintranx (round 6) does not ask: it looks for `DDBTABLES-C` and does not find it (the test root has only
  `DDBTABLES-E` and `DDBTABLES-G06`). So on lane 2 the program finds no terminal type for the console and asks;
  on sintranx it gets one that leads to `DDBTABLES-C`. Which call gives the terminal type, and the value each
  side gives, was not read this round.
