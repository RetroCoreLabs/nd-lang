# MON 70B SET-FILE-ACCESS from an ND-500 program (lane 2, 2026-12-22)

MON lane low. Why: on sintranx, `LINKAGE-LOAD-H02:DOM` (run as SYSTEM) stopped at its 45th call, an ND-500
`MON 70B CallCommand` with the text `SET-FI-ACC,DESCRIPTION-FILE:DESC,R,R,RWACD`. ndmonlib had SET-FILE-ACCESS
only for ND-100 programs (probe MONSF, `set-file-access-2026-12-09.md`).

## How it was run

`tools/image/lane2-probes.sh` with `LANE2_LINK_ALL=1` and probe `tools/image/nd500-probes/M70SF.PLNC`
(written by lane B; its FILE-STATISTICS lines given `,TERMINAL` so they do not ask for an output file).
SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of the base pack, no telnet, no XMSG.
User LANE2 (the script's work user; it cannot be SYSTEM). The emulator was stopped by its recorded PIDs.

Each case prints: case number, `N` (no error return) or `R` (error return), ERRCODE in octal. Case 9 is
`FILE-STATISTICS DESCRIPTION-FILE:DESC,TERMINAL` through 70B.

## Result (session log, in order)

| Case | Text through 70B | Printed | Return |
|---|---|---|---|
| 2 (b) | `SET-FI-ACC,DESCRIPTION-FILE:DESC,R,R,RWACD`, file not there | CR LF `NO SUCH FILE NAME` CR LF | N, 0 |
| 9 | FILE-STATISTICS, file not there | nothing | N, 0 |
| 5 | `CREATE-FILE DESCRIPTION-FILE:DESC,0` | nothing | N, 0 |
| 9 | FILE-STATISTICS | `FILE 16 : (PACK-ONE:LANE2)DESCRIPTION-FILE:DESC;1`, PUBLIC READ, FRIEND READ, WRITE, APPEND, OWN READ, WRITE, APPEND, COMMON, DIRECTORY | N, 0 |
| 1 (a) | `SET-FI-ACC,DESCRIPTION-FILE:DESC,R,R,RWACD` | nothing | N, 0 |
| 9 | FILE-STATISTICS | PUBLIC READ, FRIEND READ, OWN READ, WRITE, APPEND, COMMON, DIRECTORY | N, 0 |
| 3 (c) | `SET-FILE-ACCESS,DESCRIPTION-FILE:DESC,R,R,RWACD` | nothing | N, 0 |
| 9 | FILE-STATISTICS | the same as after case 1 | N, 0 |
| 4 (d) | `SET-FI-ACC,DESCRIPTION-FILE:DESC,R,R` | `OWN ACCESS (R,W,A,C,D IN COMBINATIONS OR N): ` at the terminal, waiting | (the run was stopped there) |

So the ND-500 answers are the ND-100 ones (MONSF). A comma straight after the command name is the separator.
Not measured: FILE-STATISTICS through 70B from an ND-500 program is not built in ndmonlib, and its "nothing for
a file not there" answer above was not looked at further.

## Built

ndmonlib: SET-FILE-ACCESS open at the ND-500 70B door, and `mon_command_run` takes a comma straight after the
command name as the separator; test `test_callcommand_70B_set_file_access_nd500` (three of its four checks failed
before the change). 70B YAML (NDInsight and ndmonlib) `calling.nd500.measured`.

Still needed for LINKAGE-LOAD-H02 on sintranx: sintranx registers no runner for ND-500 70B (ndmonlib
`mon_set_call_command` or the session hook `call_command`); sent to the core lane.
