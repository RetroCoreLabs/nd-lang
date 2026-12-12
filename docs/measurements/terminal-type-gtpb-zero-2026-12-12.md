# The terminal type 0 of GTPB: the differences tried one at a time (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of the lane-2 pack per run
(`tools/image/lane2-commands.sh`, `LANE2_TELNET_PORT=auto`, each run its own OUT-DIR). No real ND hardware was
used. Claude ran it in WSL.

Why: `terminal-numbers-2026-12-02.md` section 11 recorded that after GTPA (SYSTEM at the console, ND-500 PLANC,
17B of terminal 48 = 60B with type 7) LANE2 logged in at 48 and GTPB (ND-500, 16B of 1) gave 0. The TTF2 run of
`terminal-type-over-login-2026-12-12.md` (SET-TERMINAL-TYPE 39,93, then SYSTEM or QTT1 at 39, ND-100 probe PGTPD)
kept the type. That page named four differences; a fifth was found here: GTPA set the type **7**, TTF2 set 93.
ndmonlib BUGS M125 asks which of them gives the 0.

## Probes and command files

- `tools/image/nd100-probes/GTPD.MAC` (from the TTF2 page): ND-100 16B of 1 and of 47B; each line T, N or S, A, T.
- `tools/image/nd100-probes/STPD.MAC` (new): ND-100 17B, T = 47B, A = 135B (93).
- `tools/image/nd500-probes/GTPF.PLNC` (new): ND-500 16B of 1, 47B and 60B; each line the device, 16, R or N
  (the error return or not), ERRCODE, the type (all octal except the 16).
- `tools/image/nd500-probes/GTPA.PLNC`, `GTPB.PLNC`: the 2026-12-03 probes, built again by `lane2-probes.sh`
  (linked by LANE2).
- Commands `tools/image/lane2-commands/TTG1.cmds` to `TTG6.cmds`; how each was run is in its head lines.

The second terminal is chosen from nd100x's telnet menu: `\r` gives the first free line (terminal 39), the key
`2` gives terminal 48 (the menu listed 39, 48, 49, 50).

## Results

| Run | Changed from TTF2 | What set the type | Terminal, user | 16B of 1 at that terminal | Command |
|---|---|---|---|---|---|
| TTG1 | ND-500 reader | `SET-TERMINAL-TYPE 39,93` | 39, SYSTEM | ND-100 PGTPD `000001 S 000135`; ND-500 GTPF `1 16 N 0 135` (47B also 135, 60B 0) | 93 |
| TTG2 | 17B instead of the command | ND-100 PSTPD at the console: `000047 S 000135 000047` | 39, SYSTEM | `000001 S 000135 000001` | 93 |
| TTG3 | user LANE2 | `SET-TERMINAL-TYPE 39,93` | 39, LANE2 | `000001 S 000135 000001` | 93 |
| TTG4 | terminal 48 | `SET-TERMINAL-TYPE 48,93` | 48, SYSTEM | `000001 S 000135 000001` | 93 |
| TTG6 | type 7 | `SET-TERMINAL-TYPE 48,7` | 48, SYSTEM | `000001 S 000007 000001` | 7 |
| TTG5 | all five: the 2026-12-03 run again | ND-500 GTPA by SYSTEM at the console: `60 17 N 0`, then `60 16 N 0 7` | 48, LANE2 | ND-500 `ND (SYSTEM)GTPB`: `1 16 N 0 7`; ND-100 `000001 S 000007 000001` | 7 |

("Command" is `GET-TERMINAL-TYPE` of that terminal, typed at it and at the console after the reads.)

Also seen in TTG1: with the console's own type set to 77 (`SET-TERMINAL-TYPE,,77`), GTPF at the console gave
`1 16 N 0 115` (115B = 77), and at terminal 39 `1 16 N 0 135`: an ND-500 program's 16B of 1 reads its own
terminal, as the ND-100 call does. In a run with nothing set (`lane2-probes.sh`, LANE2 at the console) GTPF gave
`1 16 N 0 120002` for 1 and 0 for 47B and 60B; what 120002B is as a console type was not looked into.
GTPA run by LANE2 (not SYSTEM) gave `60 17 R 1003` (the error return, ERRCODE 1003B) and `60 16 N 0 0`.

## What it shows

- None of the five differences gives 0, alone or all together: the 2026-12-03 run done again (TTG5) gave 7, the
  type GTPA set, to LANE2 at terminal 48, from ND-500 and from ND-100 16B and from the command.
- So the 0 of 2026-12-03 is not explained by the program, the call, the terminal, the user or the type value. It
  does not come back on today's nd100x and pack. What else was different that day (the emulator build, the way the
  second line was connected) was not recorded, so it is not known. GUESS, NOT VALIDATED: the 2026-12-03 line
  called "48" may not have been terminal 48; that run's transcript was not kept, so this cannot be checked.
- For ndmonlib: keep the type a terminal was given while nobody was on it (as M125 already does); no case gives 0.
