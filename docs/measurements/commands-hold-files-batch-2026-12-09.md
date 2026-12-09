# HOLD, LIST-OPEN-FILES, CONNECT-FILE, CLOSE-FILE, LIST-BATCH-PROCESS, ABORT-BATCH, DELETE-REENTRANT on lane 2 (2026-12-09)

Measured by Claude for the owner on lane 2 (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a
private copy of the nd100x repository's `ND5000.IMG`); no real ND hardware. Three runs of
`tools/image/lane2-commands.sh` with `ND_WORK_USER=SYSTEM`, after the usual boot, START-SWAPPER, LOGOUT and a
new SYSTEM log-in on terminal 1. Built in ndmonlib (BUGS M97).

## HOLD

| Typed | Printed |
|---|---|
| `HOLD 2,2`, `HOLD 50,1`, `HOLD 0,2`, `HOLD 5,2` | an empty line, then `@` |
| `HOLD 1,0`, `HOLD 1,5` | an empty line, `  ERROR 12 AT  52024; ILLEGAL TIME PARAMETER`, two empty lines, `@`, then the error-device report `ERROR * 15B:14B * ... * BAK01.52024B` / `SINTRAN III Runtime System` / `Illegal time parameter` |
| `HOLD -1,2` | no `@` within 20 s (the rest of run 1 was lost). Measured again in [hold-2026-12-09.md](hold-2026-12-09.md) section 2: an empty line, then the wait, which an ESCAPE ended |
| `HOLD X,2`, `HOLD ,2` | an empty line, `ILLEGAL PARAMETER`, an empty line |
| `HOLD` | `NO. OF UNITS: ` then `TIME UNIT: ` |
| `HOLD 2` | `TIME UNIT: ` |
| `HOLD 1,3` | an empty line and `@`. This run's note of "within 20 s" was wrong: timed with DATCL in [hold-2026-12-09.md](hold-2026-12-09.md) section 1 it waited a minute, as unit 3 is in 104B |

The time between the typing and `@` was not recorded, except that the DATCL before and after `HOLD 5,2` were 9 s apart.

## LIST-OPEN-FILES

`OUTPUT FILE: ` is asked for the bare command. `TERMINAL`, an empty answer, `LIST-OPEN-FILES TERMINAL` and
`LIST-OPEN-FILES,,` all list to the terminal: an empty line, one line a file, an empty line:

```
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)CF1:DATA;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)CF2:DATA;1
```

With no file open, the two empty lines only.

## CONNECT-FILE and CLOSE-FILE

The questions are `FILE NAME: `, `FILE NUMBER (OCT): ` and `ACCESS MODE (R,W,RW,RX,WX,WA,RC,WC): `. `CONNECT-FILE CF1:DATA,104`
asked only the access mode. An open prints nothing. The refusals print an empty line and the text:

| Case | Text |
|---|---|
| mode Q, with CF1 open W by the own terminal | ILLEGAL CHARACTER IN PARAMETER |
| NOSUCH:DATA | NO SUCH FILE NAME |
| CF1 open W, asked R with number 101 (its own), 0, 77, empty, 104 | FILE ALREADY OPENED FOR WRITE BY YOU |
| CF2 open R as 102, asked RW as 103 | FILE ALREADY OPEN |
| CF2 not open, number 101 (CF1's) | FILE NUMBER ALREADY USED |
| CF2 not open, number empty or 1 | FILE NUMBER OUT OF RANGE |
| CF1 open W as 101, asked W as 101 again | FILE ALREADY OPEN |

CLOSE-FILE asks `FILE NUMBER (OCT): ` (also for `CLOSE-FILE ` with a blank). `CLOSE-FILE 101` (open) closes it and prints
nothing. `CLOSE-FILE 101` again, and `CLOSE-FILE 105` (not open), print nothing. `CLOSE-FILE 100` closed the scratch file
(it was gone from the list). `CLOSE-FILE X` and the answer `DATCL` printed an empty line and NOT OCTAL NUMBER.
`CLOSE-FILE -1` closed every file (the scratch file was already closed). `CLOSE-FILE 101,102` printed nothing.

ESCAPE at `@` with CF1 open W as 101: LIST-OPEN-FILES was empty after it.

## LIST-BATCH-PROCESS and ABORT-BATCH

`LIST-BATCH-PROCESS` and `LIST-BATCH-PROCESS X` print the same list: an empty line, `      1 IDLE,    NO USER LOGGED IN` for a
running process, `      2 PASSIVE` and so on to 5, and an empty line. No question.

| Typed | Printed |
|---|---|
| `ABORT-BATCH 1` (idle) | an empty line; 1 is PASSIVE after it |
| `ABORT-BATCH 3` (passive) | an empty line and ` BATCH PROCESS PASSIVE` |
| `ABORT-BATCH 9` | an empty line and ` NO SUCH BATCH` |
| `ABORT-BATCH X` | an empty line, `ILLEGAL PARAMETER`, an empty line |
| `ABORT-BATCH` | `BATCH NUMBER: ` |

## DELETE-REENTRANT

LIST-REENTRANT on this pack showed `ND-500 STANDARD DOMAIN:    CAT-CAT5-B`, the same for `NC-A`, and
`0B 1B 130B BACKUP-SYSTEM-I`, then an empty line.

| Typed | Printed |
|---|---|
| `DELETE-REENTRANT NOSUCH`, or `DELETE-REENTRANT` then the answer `NOSUCH` to `NAME: ` | `NO SUCH NAME` with no empty line before it |
| `DELETE-REENTRANT BACKUP-SYSTEM-I` (after CLOSE-FILE 100 and -1) | an empty line, `NO SCRATCH FILE OPENED WITH FILE NO. 100`, an empty line, `SEGMENT NUMBER     130B IS NOT CLEARED`; BACKUP-SYSTEM-I was gone from the list after it |
| `DELETE-REENTRANT NC-A` | an empty line, `ND-500 STANDARD DOMAIN,`, `USE THE ND-500-MONITOR COMMAND DELETE-STANDARD-DOMAIN`; the domain stayed |

Not measured: DEFINE-REENTRANT-PROGRAM, LOOK-AT.
