# Lane B round 6: the last phase-1 stops and the phase-2 rows (2026-12-14)

sintranx: `~/repos/sintranx` master cccd8b7 as checked out, nd100x dd3b395, ndmonlib from its own folder (6b155c3,
then 0d18fec), built Debug into `~/lb6-work/build`. Headless on a copy of the owner's root (`~/lb6-work/root`, the
`link` entry taken out of `SINTRANX/settings/XMSG.json`), MCP port 5895, `--mon-log`. Each row: a new terminal,
LOGOUT, ESCAPE, the user and an empty password, the program name, the input, ESCAPE; each step waited until the
terminal had been quiet for 2.5 s. Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`,
`lane2-nd100.sh`), each run with its own OUT-DIR under `~/lb6-work` and LANE2_TELNET_PORT=auto.

## Phase 1: the two stops left

| Program | Lane 2 | sintranx before | Now |
|---|---|---|---|
| UE-LOGIN-NO-B00 (SYSTEM) | prints nothing; HELP not echoed, ESCAPE does nothing | stop: 70B with "an empty name" | prints nothing, takes no input, as lane 2 (ndmonlib 0d18fec) |
| FONTLOAD (SYSTEM), HELP typed | an empty line, NO SUCH FILE NAME, then its Xerox text and back to @ | stop: APPEND-SPOOLING-FILE not built | not built: ndmonlib BUGS M145 |

UE-LOGIN-NO-B00 calls 70B (and then 317B, again and again) with the text at 13605B: words 0 0 0 47B, seven 0 bytes
and the apostrophe (read in sintranx's monitor-call log). Probes on lane 2, SYSTEM, D T X loaded 1 2 3:

- `MPBM`: the empty text (the apostrophe alone) and three spaces: nothing printed, P+1, A D T X as loaded.
- `MPBN`: the seven 0 bytes and the apostrophe: nothing printed, P+1, A D T X as loaded.

FONTLOAD gives `APP-SPOO <the name typed>`, spaces, `(ND-OP)XEROX:INIT,1, ` (with HELP typed). Probe `MPBL` (run
with `lane2-commands/LB6P.cmds`; twice the run stage of `lane2-nd100.sh` kept no text of it, cause not read):

- that line: an empty line, NO SUCH FILE NAME, P+1;
- `CREATE-FILE QQL1:DATA,0`, then `APP-SPOO HELP QQL1:DATA,1,`: again NO SUCH FILE NAME, so HELP is the name not
  found (HELP:PROG exists under SYSTEM on that pack);
- `APP-SPOO LINE-PRINTER QQL1:DATA,1,`: `TEXT (TERMINATED WITH '): ` and a wait for the text.

The command body APPES 163235B in S3FS is not carved, so how it looks up the peripheral file is not known; it is
not built (S3CP port rule: port the routine, not its answers).

## BACKUP-H06's message file

`UE-ERMSG-EN-B:ERR` is in the owner's root `~/sintranx-test/root`: SYSTEM's `UE-ERMSG-EN-B00.ERR` (the name is an
abbreviation; `UE-ERMSG-EN-C09` does not match it). Nothing to install.

## Phase 2: the compiler rows

Lane 2 one program a log-in (`lane2-commands/LB6D.cmds`, `LB6F.cmds`) and all in one log-in (`LB6R.cmds`).

| Program (SYSTEM) | Lane 2 | sintranx | Result |
|---|---|---|---|
| CC-COM-100 | prints nothing, HELP echoed, ESCAPE: USER BREAK AT 154020B | the same, the same address | same |
| DEBUGGER | ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS, PAGE NO.: 100 (also twice on one terminal) | the same when it is the first debugger since sintranx started | same, see below |
| DEBUGGER-F01:BPUN (BPUN-FILES, LOAD-BINARY) | the same ERROR 14 AT 7 | stop: 205B "a second debugger slot" after DEBUGGER ran on another terminal | open (BUGS M113) |
| DMAC-1915E | banner; after HELP it runs on: 150 s later ESCAPE gave USER BREAK AT 126071B (126111B, 126135B in other runs) | banner; HELP read (H E L P CR), then ERROR 24 AT 126311; ILLEGAL INSTRUCTION with no monitor call between | differs, open |
| FMAC-1920C | prints nothing, HELP not echoed; ESCAPE: USER BREAK AT 2214B, 67635B (two runs) | the same; USER BREAK AT 113107B | same (the address moves on lane 2 itself) |
| PLANC-100-B-I01 | prints nothing; HELP and ESCAPE do nothing (the terminal took nothing more) | the same; thousands of 27B calls | same |
| ND-500-MON-J | banner `ND-500/5000 MONITOR Version J04`, `ND-5000:`, HELP: `Command:` | stop: MON 60B from an ND-100 program | open (BUGS M143, waits for a decision) |

**DEBUGGER and the second slot.** 205B function 0 keeps one debugger slot (MonSystem.debug_programs[0]) and does not
free it when the program ends. Real SINTRAN keeps 1..MXSDB-1 slots (NPL GETDSEG, RP-P2-MONCALLS.NPL 106252B; MXSDB is
the word at 5114B, set at start from the number of debugger segments, PH-P2-OPPSTART.NPL 051213B) and frees one only
in RELDSEG. A second terminal on lane 2 could not be logged in (`SYSTEM UNAVAILABLE` on terminal 39), so a second
slot was not measured.

**DMAC-1915E.** Round 11 wrote ERROR 24 AT 126311 for lane 2 too; three runs today (all the first program of the
log-in, HELP typed after 2 s quiet) did not get it in 150 s. An earlier run after DEBUGGER in the same log-in gave
ERROR 14 AT 13120, PAGE NO.: 105. The first difference was not found: the monitor calls on sintranx are the same
until the input; the instruction at 126311B was not read.

**Not part of the rows.** An earlier sintranx run without the LOGOUT step: a new terminal is already logged in as
SYSTEM, and `SYSTEM-CONFIG` started on it at the same time as the row's program, so its output (SYSTEM CONFIGURATION
A00 and a 60B stop) was mixed into DMAC-1915E's and FMAC-1920C's. Those runs are not counted.
