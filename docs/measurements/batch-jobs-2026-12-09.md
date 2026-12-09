# Batch jobs on lane 2 (2026-12-09)

Why: sintranx BUGS S41 - SINTRAN runs its start-up through a batch job (lane 2's last initial command is
`APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`), and sintranx had no batch jobs.

How: a private copy of the lane-2 pack, `tools/image/lane2-commands.sh` with the job files put on the pack
(LANE2_FILES) and ND_WORK_USER=SYSTEM; the output files read back with ndtool. Bytes below have the parity bit
taken off. Each case was run once unless said otherwise.

## 1. The output file

- It is APPENDED to, never written over. The base pack's `(SYSTEM)SYSTEM-OUTPUT-1:SYMB` was 1053 bytes; after a
  boot it was 2190 bytes, the boot's job after the old text. BO5 held two jobs, one after the other.
- An output name typed without a type gets `:SYMB` (the boot's job went to `SYSTEM-OUTPUT-1:SYMB`).
- The file is written with even parity, as other SINTRAN text files.

Heading, exactly (the `@ENTER` line itself is not echoed):

```
\f\r\n SINTRAN III - VSX/500 L\r\n--- RETROCORE EMULATED L ---\r\n\r\n --- SINTRAN III BATCH PROCESSOR ---\r\n
\r\n USER SYSTEM ENTERED AT 09.35.06     16 DECEMBER   1988\r\n\r\n\r\nMAXIMUM TIME IS      1 MINUTES\r\n\f\r\n
```

(one string; the line break above is only for reading). The second line is the system's own name text.

The job's lines are echoed as in a MODE job: `@CC TEXT\r\r\n\r\n`.

End of a job that ends normally (two ESC):

```
\r\n BATCH USER LOGGED OUT AT <time> <date>\r\n\r\n ND-100 CPU TIME USED IS    0 SECS\r\n TIME LOGGED ON IS    0 SECS\f\r\n
```

End of an aborted job: `ILLEGAL COMMAND\r\n *** BATCH JOB ABORTED ***\r\n\r\n BATCH USER LOGGED OUT AT ...` and the
rest as above.

## 2. Inside a job

| Line in the job | What lane 2 did |
|---|---|
| `@LOGOUT` | `ILLEGAL COMMAND`, the job is aborted (BJ5) |
| `@NOSUCHCMD` | `"NOSUCHCMD"\r\nNO SUCH FILE NAME\r\n\r\n`, the job goes on |
| `@ABORT-BATCH-ON-ERROR` | `"ABORT-BATCH-ON-ERROR"\r\nTOO LONG PARAMETER`: not a command on this system |
| `@DELETE-FILE NOSUCHF` | `\r\n\r\nNO SUCH FILE NAME\r\n`, the job goes on |
| `@MODE <file>:MODE,,` | runs the MODE file inside the job |
| `@XMSG-COMMAND` and its lines | the program reads its input (to EXIT) from the job file |
| `@WHO-IS-ON` | `===>    670  SYSTEM` |
| `@LIST-BATCH-PROCESS` | `      1 ACTIVE, USER SYSTEM LOGGED IN` |
| two ESC, then `@ENTER` | a new job from the same file, into the same output file |

After the boot's job (ended normally) 670 is still listed by WHO-IS-ON; after an aborted job (BJ5) it is not.
Measured once each.

## 3. Typed at the terminal

| Typed | Answer |
|---|---|
| `APPEND-BATCH 1,BJ3:BATC,BO3` | `\r\n`, the job is queued |
| `APPEND-BATCH 9,...` | `\r\n NO SUCH BATCH\r\n` |
| `APPEND-BATCH 2,...` (process 2 passive) | `\r\nBATCH PASSIVE\r\n` |
| `APPEND-BATCH` | asks `BATCH NUMBER: `, `INPUT FILE: `, `OUTPUT FILE: ` |
| `APPEND-BATCH 1,BJ1:BATC,...` (no such file) | `\r\nWARNING, FILE DOES NOT EXIST: (SYSTEM)BJ1:BATC\r\n`, queued anyway; then on the error device: `ERROR * 15B:6B * <date> * BCH01.12214B / SINTRAN III Runtime System / Batch input error / No such file name` |
| `APPEND-BATCH 1,...,TERMINAL` | the job's output comes out on that terminal |
| `LIST-BATCH-QUEUE` | asks `BATCH NUMBER: ` (no empty line before) |
| `LIST-BATCH-QUEUE 1`, empty | `EMPTY\r\n` |
| `LIST-BATCH-QUEUE 1`, two waiting | `      1  (SYSTEM)BJ2:BATC BO2:SYMB\r\n      2  (SYSTEM)BJ4:BATC BO4:SYMB \r\n` (the last line ends in a space; the job running is not listed) |
| `DELETE-BATCH-QUEUE-ENTRY 1,BJ4:BATC,BO4:SYMB` | `NO SUCH ENTRY\r\n`, although the queue lists `(SYSTEM)BJ4:BATC` - the spelling that takes an entry off is not found yet |

Error-device texts from the batch process:

- first line not `@ENTER` (BJ2): a date line, `*****BATCH ERROR; BATCH NUMBER      1`, `@ENTER COMMAND NOT FIRST COMMAND`,
  `IN BATCH-INPUT FILE: (SYSTEM)BJ2:BATC`; the output file stays empty.
- no such user (BJ6): `THERE IS NO USER NOSUCHUSER WITH THE SPECIFIED PASSWORD`, `BATCH-INPUT FILE: (SYSTEM)BJ6:BATC`.

## 4. Start-up

- The pack's `(SYSTEM)LOAD-MODE:BATC` is `@ENTER SYSTEM,,,`, then SINTRAN-SERVICE-PROGRAM START-XMSG, HOLDs,
  START-SERVERS, ND-500-MONITOR LOAD-CONTROL-STORE and START-SWAPPER, then two ESC.
- The pack also holds ND's own example pair: `XMSG-STARTEX:BATC` (an `@ENTER` job that runs
  `@MODE (SYSTEM)XMSG-STARTEX:MODE,,` and ends with two ESC) and `XMSG-STARTEX:MODE`. One MODE file serves both
  the batch job at boot and a hand-typed `@MODE`.
- `(SYSTEM)LOAD-MODE:OUT` on the pack is old and not written by the boot.

## 5. Not measured / open

- The carve of S3CP APPEND-BATCH (103354B) is not done: code and data are mixed there.
- One job alone in LIST-BATCH-QUEUE (does its line end in a space?); a ninth job (queue full); another user than
  SYSTEM; one ESC alone in a job; a job's project and password fields; ND-500 time in the trailer.
  ndmonlib stops on each by name.

## 6. sintranx run (ndmonlib working tree, sintranx working tree, headless, MCP 5923, test-root copy)

The start-up `BATCH` + `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`, with LOAD-MODE:BATC running
`@MODE (SYSTEM)XMSG-START:MODE,,` (XMSG-COMMAND: local system 900; LANE2 100, LANEB 200, RETROIO 901; route LANEB
via LANE2), wrote the heading, the echoed lines, XMSG-COMMAND's `Ok` answers and the trailer into
SYSTEM-OUTPUT-1:SYMB in the forms of section 1. Differences seen: the second heading line (the system name text)
is missing, and the date is shifted as sintranx shifts dates.

Open (sintranx BUGS S41): after the job ran XMSG-COMMAND, WHO-IS-ON listed a SYSTEM on terminal 1 and the desktop
terminal got 36, so `CONNECT-TO` stopped at 230B ("on a terminal other than 1 was not measured"). With a job of
only `@CC` the desktop terminal was 1. `C-T: LIST-SYSTEMS` after start-up is therefore not shown yet.
