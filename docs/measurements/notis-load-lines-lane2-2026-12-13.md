# Lines of the NOTIS load mode files on SINTRAN III L (2026-12-13)

Why: the 7 NOTIS load mode files in the test root (`(NOTIS)BG-100-DUMP-C`, `DS-LOAD-SW-D04`, `DUMP-DRAW-B-100`,
`ID-LOAD-SW-B06`, `IR-100-DUMP-G`, `NCALC-DMP-SW-D03`, `WP-100-DUMP-N`, all :MODE) were run on a copy of the root in
sintranx (build-20261213-2250, link taken out of XMSG.json, MCP port 5893), and these lines did something other than
SINTRAN does, or stopped by name:

| Line | sintranx | File |
|---|---|---|
| `@@        DUMP NOTIS-BG DEFINITION PROGRAM   @@` | `DUMP: not in sintranx yet` | BG |
| `@@  Install NOTIS-DRAW graphic editor` | `NO SUCH FILE NAME` | DRAW |
| `Y  The message "Segment Name Not Defined" can be ignored` (at the RT LOADER's `*`) | `RT-LOADER: YES with text after it (not measured)`, job aborted | DS, ID |
| `DUMP-PROGRAM-REENTRANT NOTIS-CALC-SW-D03 ...` | `the reentrant list is full, or the name is too long` | NCALC |
| `DUMP-PROGRAM-REENTRANT IR-UPDATE-SW-G, ...` | `a bank not on a page that needs more than one piece of the loader's buffer (not measured)` | IR |

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, private copy of `ND5000.IMG`, run by Claude with
`tools/image/lane2-commands.sh`, ND_WORK_USER=SYSTEM: `lane2-commands/NTS.cmds` (typed at @) and `MDA.cmds` (a mode
file `(SYSTEM)MDA:MODE`, lines ending CR LF).

## 1. @ lines (MDA in a mode file, NTS typed)

In the mode file each of `@ ====`, `@@@@@@@@`, `@@  Install NOTIS-DRAW graphic editor` and
`@@        DUMP NOTIS-BG DEFINITION PROGRAM      @@` printed the line and an empty line and ran nothing.
`@new system` printed `"NEW"`, `NO SUCH FILE NAME` (as sintranx does). Typed at the @ prompt, the same lines and
`@new system` printed an empty line and `@`.

## 2. Y comment lines at the RT LOADER's prompt (NTS)

`Y  The message "Segment Name Not Defined" can be ignored`, `Y`, `Y Removing old server`,
`Y The messages "No Such RT-Program Name" and`, `Y ----------`, `YES`: each gave only `*` again.

## 3. Subsystem name length (NTS)

`DUMP-PROGRAM-REENTRANT NOTIS-CALC-SW-D03 (SYSTEM)NCALC-S1-SW-D03:PROG NC1SWD` (17 characters): empty line, `@`;
listed `0B 1B 132B NOTIS-CALC-SW-D03`. With `NOTIS-CALC-SW-D03X` (18): empty line, `TOO LONG SUBSYSTEM NAME`, empty
line, `@`, nothing made. Typed as a program name, `NOTIS-CALC-SW-D03X` gave `"NOTIS-CALC-SW-D03X"`,
`TOO LONG PARAMETER`.

## 4. IR-UPDATE-SW-G

See `dump-reentrant-bpun-lane2-2026-12-13.md` section 3.

## Built

ndmonlib cf082ec (mon_mode.c, mon_rt_loader.c, mon_segments.c, mon_command_line.c); tests command_line
`notis_load_lines`, `two_piece_bank`, rt_loader `YES A COMMENT`.
