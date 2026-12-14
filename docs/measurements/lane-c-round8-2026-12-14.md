# Lane C, round 8 (2026-12-14): the terminal type a program is given

sintranx runs: sintranx master cccd8b7 plus the change below, built in lane C's own folder, on a copy of
core lane 28's run copy of the owner's root, MON log through the app's MCP server (port 5891).

## 1. Where PED-ENG-J gets its terminal type, and why it looked for DDBTABLES-C

The MON log of PED-ENG-J on sintranx, in order (ND-100 program, terminal 45B):

- 50B OpenFile `UE-ERRORS-ENG-A:ERR` (file 101B), 143B ExecutionInfo, then **16B GetTerminalType** with T 45B.
- Before it opens the table file: 263B GetDeviceType (gave D 5, T 1), 16B GetTerminalType again, then
  **50B OpenFile `DDBTABLES-C:VTM`**. PED asks for `DDBTABLES-C` whatever the terminal type is: the same open
  came with type 0 and with type 93.
- The root has `DDBTABLES-E` and `DDBTABLES-G06` in SYSTEM but no `DDBTABLES-C*`. The lane-2 pack has
  `DDBTABLES-C11:VTM`, and the short name `DDBTABLES-C` finds it.

Checked on sintranx with `DDBTABLES-C11.VTM` (from the lane-2 pack's backup) put into SYSTEM of the root copy:

| Terminal type MON 16B gives | What PED-ENG-J does |
|---|---|
| 0 (no DEVICES.JSON) | `Available terminal types are:` and the same list as lane 2 - as lane 2 |
| 93 (DEVICES.JSON `{"terminal_type": 93}`) | starts its full-screen editor (`PED: - ND Program Editor - Version J`) |

So the difference with lane 2 was the missing `DDBTABLES-C` file in the root, not the type. With the file there,
type 0 gives what lane 2 gives. Lane 2's console reads type 0 (it asks); sintranx reads 93, the owner's default
of 2026-12-12, so PED does not ask on sintranx. That difference is the owner's choice, not a fault.

## 2. The terminal type is no longer set when a window opens

Until now sintranx set type 103 in two places of `src/app/main.c` (window open, console log-in). The owner's
answer of 2026-12-12 is that the type comes from the logical-device database, unset reads 0, and it is not set at
window open. Changed in sintranx:

- both calls removed; MON 16B now reads the terminal's record (ndmonlib `mon_device_records.h`, start values
  from the root's `DEVICES.JSON`, 0 when it gives none);
- `make run` and `make run-sanitize` make `DEVICES.JSON` with type 93 for a fresh root (an existing one is never
  touched), next to `USERS.JSON`;
- test `tests/test_mcp_app.py terminals_window`: a root with `DEVICES.JSON` 93 shows its terminal window with type
  93. Before the change it failed (the row showed 103); after it, passes.

NOTIS-IR-SW-G (core lane 28 saw MON 16B give 103) gets the root's type the same way: 0 on a root with no
`DEVICES.JSON`, so it asks as on lane 2; 93 where the file gives 93. Not rerun this round.

## 3. The phase-4 games and the float unit

Each run in the nd100x shell (root copy as above), typed only the program name, 12 s, with `--fpp=32` and
`--fpp=48`, float instructions counted with `--trace-float`:

| Program | 32-bit unit | 48-bit unit | Depends on the unit |
|---|---|---|---|
| BACKGAMMON (NO-GA) | stops after 21 float instructions | draws the board (3,522 float) | yes |
| XKATTEJAKT (GAMES) | 350,038 float instructions, prints in a loop until stopped | prints "hulen er stengt", ends (189 float) | yes |
| CASTLE (NO-GA) | 430,635 instructions, 2,666 float | the same | no, up to its first question |
| SPILL-32 (GAMES) | 40,226 instructions, 5 float | 40,209, 5 float | no, up to its first question |

Written under question 6 of `docs/measurements/test-system-layout-2026-12-13.md`.

## Not reached this round

- XMSG-KERNEL-L03 trace comparison from the first instruction (item 2). Only one side was traced: the nd100x
  shell (`RUN-PROGRAM XMSG-KERNEL-L03`, 48-bit unit) loads the :BPUN and starts at 120000B with every register
  0; the first 300,000 instructions go round one path from 120000B through 120607B (`JMP I ,B ,X -167` back to
  120000B), mostly `STZ` words, with no monitor call. Neither the lane-2 trace nor the sintranx one (which
  broke at 75424B, not in that range) was taken, so the first difference is not known.
