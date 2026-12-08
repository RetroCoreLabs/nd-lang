# WHO-IS-ON's `670 SYSTEM` on lane 2 is batch process 1 (2026-12-08)

For sintranx BUGS S41 item 1. Measured by Claude for the owner on lane 2 (SINTRAN III VSX/500 L on nd100x
with its emulated ND-5000); no real ND hardware.

## Setup

`tools/image/lane2-commands.sh OUT CMDS` with `ND_WORK_USER=SYSTEM`, a private copy of the lane-2 pack
(nd100x repository `ND5000.IMG`, only read). The boot prints `BATCH NUMBER = 1` (the pack's initial
commands end with `BATCH` and `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`). After the usual
SYSTEM log-in, START-SWAPPER, LOGOUT, SYSTEM logs in again on terminal 1 and the commands below are typed.

## Result

- Before: WHO-IS-ON lists `1 SYSTEM` and `670 SYSTEM`; LIST-BATCH-PROCESS shows process 1
  `IDLE, NO USER LOGGED IN`, processes 2-5 `PASSIVE`; LIST-BATCH-QUEUE 1 says `EMPTY`.
- `ABORT-BATCH 1` (no question, back to @).
- After: WHO-IS-ON lists only `1 SYSTEM`; LIST-BATCH-PROCESS shows process 1 `PASSIVE` like 2-5.

So `670 SYSTEM` is the session of batch process 1, started by the initial commands' `BATCH`: aborting
that batch process removes it from WHO-IS-ON. Note that LIST-BATCH-PROCESS prints `NO USER LOGGED IN` for
that process while WHO-IS-ON names SYSTEM on 670 - both are copied here as printed.

Side notes from the same run (not about 670): `LIST-BATCH-QUEUE` with no parameter asks `BATCH NUMBER:`;
the next line typed (`TERMINAL-STATUS 670`) was taken as that answer and gave `ILLEGAL PARAMETER`, so
TERMINAL-STATUS was not run. `LIST-TERMINAL-TYPE 670` and `LIST-LOG-IN-TERMINALS` gave `TOO LONG PARAMETER`
(these names are not commands of this SINTRAN in that form; not looked into).

## Transcript (after the boot and log-in)

```
[typed: WHO-IS-ON]
WHO-IS-ON
===>      1  SYSTEM
        670  SYSTEM
@
[typed: LIST-BATCH-PROCESS]
LIST-BATCH-PROCESS
      1 IDLE,    NO USER LOGGED IN
      2 PASSIVE
      3 PASSIVE
      4 PASSIVE
      5 PASSIVE
@
[typed: LIST-BATCH-QUEUE 1]
LIST-BATCH-QUEUE 1
EMPTY
@
[typed: LIST-BATCH-QUEUE]
[no '@|FILE' within 30 s after: LIST-BATCH-QUEUE]
LIST-BATCH-QUEUE
BATCH NUMBER: 
[typed: TERMINAL-STATUS 670]
TERMINAL-STATUS 670
ILLEGAL PARAMETER
@
[typed: LIST-TERMINAL-TYPE 670]
LIST-TERMINAL-TYPE 670
"LIST-TERMINAL-TYPE"
TOO LONG PARAMETER
@
[typed: LIST-LOG-IN-TERMINALS]
LIST-LOG-IN-TERMINALS
"LIST-LOG-IN-TERMINALS"
TOO LONG PARAMETER
@
[typed: WHO-IS-ON]
WHO-IS-ON
===>      1  SYSTEM
        670  SYSTEM
@
[typed: ABORT-BATCH 1]
ABORT-BATCH 1
@
[typed: ]
@
[typed: WHO-IS-ON]
WHO-IS-ON
===>      1  SYSTEM
@
[typed: LIST-BATCH-PROCESS]
LIST-BATCH-PROCESS
      1 PASSIVE
      2 PASSIVE
      3 PASSIVE
      4 PASSIVE
      5 PASSIVE
@
==== stop ====
LOGOUT
 09.35.32     16 DECEMBER   1988
--EXIT--
stopped PIDs 1969283 1969288: 1969283 gone 1969288 gone
```
