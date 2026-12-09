# BATCH, SET/GET-ERROR-DEVICE, LIST-INITIAL-COMMANDS, LIST-RT-ACCOUNT, LIST-SERVERS on lane 2 (2026-12-09)

For sintranx BUGS S41. Measured by Claude for the owner on lane 2 (SINTRAN III VSX/500 L on nd100x with its
emulated ND-5000, a private copy of the nd100x repository's `ND5000.IMG`); no real ND hardware. Two runs of
`tools/image/lane2-commands.sh` with `ND_WORK_USER=SYSTEM`, after the usual boot, START-SWAPPER, LOGOUT and a
new SYSTEM log-in on terminal 1.

## Results

- A bare `BATCH` (after `ABORT-BATCH 1`) prints an empty line and `BATCH NUMBER =      1`; WHO-IS-ON then
  lists `670  SYSTEM` again, with no job queued. A second `BATCH` with process 1 running starts process 2:
  `BATCH NUMBER =      2`, and WHO-IS-ON lists `672  SYSTEM` (not 671). Processes 3 to 5 not measured.
- `SET-ERROR-DEVICE 1` prints an empty line; `GET-ERROR-DEVICE` prints `ERROR DEVICE:      1` with no
  empty line before it.
- `LIST-INITIAL-COMMANDS` asks `OUTPUT FILE: `; to TERMINAL: an empty line and the four initial commands of
  the pack, one a line.
- `LIST-RT-ACCOUNT` (SYSTEM): empty line, `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME`,
  empty line. Which file it looks for is not read yet.
- `LIST-SERVERS` asks `OUTPUT FILE: `; to TERMINAL the server table (NKSERV, NKNAME, PROMAN, EVMESG,
  BOPCOM, MTSERV) as in sintranx `tests/bak-corpus/fourth.expected/09.out`.
- The pack's `(SYSTEM)LOAD-MODE:BATC` (the job the last initial command appends) starts with
  `@ENTER SYSTEM,,,` and runs SINTRAN-SERVICE-PROGRAM START-XMSG, HOLDs, START-SERVERS,
  `(SYSTEM)ND-500-MON-J` LOAD-CONTROL-STORE and START-SWAPPER.

## Transcript, run 1 (after the log-in)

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
[typed: ABORT-BATCH 1]
ABORT-BATCH 1

@
[typed: WHO-IS-ON]
WHO-IS-ON

===>      1  SYSTEM
@
[typed: BATCH]
BATCH

BATCH NUMBER =      1
@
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
[typed: LIST-INITIAL-COMMANDS]
LIST-INITIAL-COMMANDS
OUTPUT FILE: 
[typed: TERMINAL]
TERMINAL

ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0
SET-ERROR-DEVICE 1
BATCH
APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1
@
[typed: GET-ERROR-DEVICE]
GET-ERROR-DEVICE
ERROR DEVICE:      1
@
[typed: LIST-RT-ACCOUNT]
LIST-RT-ACCOUNT

ACCOUNTING ERROR: FILE SYSTEM ERROR:
NO SUCH FILE NAME

@
[typed: LIST-SERVERS]
LIST-SERVERS
OUTPUT FILE: 
[typed: TERMINAL]
TERMINAL
    INDEX   START-CODE    PROGRAM    VERSION
      0B       2B         NKSERV     C02 September 26, 1988
      1B       0B         NKNAME     C02 September 22, 1988
      2B       2B         PROMAN     C02 September 26, 1988
      3B       0B         EVMESG     ?
      4B       2B         BOPCOM     VERSION C02 SEPTEMBER 22, 1988
      5B       2B         MTSERV     MTAD-SERVER. B03 September 28, 1988 

@

```

## Transcript, run 2 (after the log-in)

```
[typed: SET-ERROR-DEVICE 1]
SET-ERROR-DEVICE 1

@
[typed: GET-ERROR-DEVICE]
GET-ERROR-DEVICE
ERROR DEVICE:      1
@
[typed: BATCH]
BATCH

BATCH NUMBER =      2
@
[typed: WHO-IS-ON]
WHO-IS-ON

===>      1  SYSTEM
        670  SYSTEM
        672  SYSTEM
@
[typed: LIST-BATCH-PROCESS]
LIST-BATCH-PROCESS

      1 IDLE,    NO USER LOGGED IN
      2 IDLE,    NO USER LOGGED IN
      3 PASSIVE
      4 PASSIVE
      5 PASSIVE

@
[typed: LIST-INITIAL-COMMANDS]
LIST-INITIAL-COMMANDS
OUTPUT FILE: 
[typed: LINE-PRINTER]
LINE-PRINTER

NO SUCH LOGICAL UNIT

@

```
