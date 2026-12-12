# LIST-RT-ACCOUNT with RT accounting entries, and START-RT-ACCOUNT / STOP-RT-ACCOUNT (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack
(`tools/image/lane2-commands.sh`, no telnet port), user SYSTEM on terminal 1. Run by an AI session. Command files
`tools/image/lane2-commands/ACC1.cmds` and `ACC2.cmds`. For ndmonlib BUGS M106 (LIST-RT-ACCOUNT with entries in
RTPROJ:DATA stops by name). Owner's decision: sintranx prints a fixed small number in place of real figures, so
what matters here is the layout.

## 1. How the entries were made

The pack has no ACCOUNTING-SERVICE-PROGRAM and no ACCRT file (`ndtool -t`), so RTPROJ:DATA was written on the
host in the layout of the accounting manual ND-10315B table II and put on SYSTEM with `LANE2_FILES`: blocks of
12 words; block 0 word 1 = the index of the last block; block n = words 1-4 the RT program name, words 5-12 the
project name, both ASCII padded with spaces, no parity, no apostrophe. ACC2's file (5 blocks, 120 bytes):

| Block | RT program | Project |
|---|---|---|
| 0 | word 1 = 4 | |
| 1 | `DMASRV  ` | `PROJA` + 11 spaces |
| 2 | `DMAFR   ` | `PROJECTBBBBBBBBB` (16 letters) |
| 3 | `DMATO   ` | `PC` + 14 spaces |
| 4 | `XMFIDO  ` | `SYSP` + 12 spaces |

Then `START-RT-ACCOUNT <name>` for each program to be listed. The command's name is START-RT-ACCOUNT (S3CP
table row 224, routine 122146B, class RT and SYSTEM); `START-RT-ACCOUNTING`, the manual's spelling, gives
`"START-RT-ACCOUNTING"` and `TOO LONG PARAMETER` (ACC1).

## 2. START-RT-ACCOUNT and STOP-RT-ACCOUNT (ACC2)

The carve of 122146B (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis`): MON 122,
open the file, MON 76 block size 14B, read block 0 (the count), GRTDA (151B) of the name, the RT description
address must be at or above 14773B and below 23337B (cells 122313B, 122314B), then the name is searched block by
block. On this pack 14773B is DMASRV and 23337B is BAK01 (LIST-RT-PROGRAMS), so only DMASRV, DMAFR, DMATO and
DMASL can be accounted; every RT program before them is a system one.

| Typed | Printed |
|---|---|
| `START-RT-ACCOUNT DMASRV` (in the file) | an empty line, `@` |
| `START-RT-ACCOUNT XMFIDO` (in the file, a system RT program) | empty line, `ILLEGAL RT REFERENCE` |
| `START-RT-ACCOUNT DMASL` (allowed range, not in the file) | empty line, `RT PROG NOT IN FILE` |
| `START-RT-ACCOUNT NOSUCH` | empty line, `ILLEGAL RT REFERENCE` |
| `START-RT-ACCOUNT` | `RT PROGRAM:`; an empty answer: its line end, an empty line, `ILLEGAL RT REFERENCE` |
| `START-RT-ACCOUNT DMASRV` a second time | an empty line (no message) |
| `STOP-RT-ACCOUNT DMAFR` (started) | an empty line; DMAFR is gone from the list |
| `STOP-RT-ACCOUNT DMAFR` again, `STOP-RT-ACCOUNT DMATO` (never started) | an empty line each, no message |

Every line above is followed by `@`; each message is one line between the empty line and `@`.

## 3. LIST-RT-ACCOUNT (the layout)

Raw console bytes (session.log), DMASRV and DMAFR started:

```
@LIST-RT-ACCOUNT\r\n
\r\n
DMASRV     PROJA                DMASRV      0 SECS\r\n
DMAFR      PROJECTBBBBBBBBB      DMAFR      0 SECS\r\n
@
```

Column by column, measured on these two lines:

| Columns | What |
|---|---|
| 1-8 | the RT program name from RTPROJ:DATA, 8 characters as stored (4 words, padding spaces printed) |
| 9-11 | 3 spaces |
| 12-27 | the project name, 16 characters as stored (8 words) |
| 28-38 | the RT program's name as GRTNA (152B) gives it, right-aligned in 11 (`     DMASRV`, `      DMAFR`); only 5- and 6-letter names seen |
| 39-45 | the time, decimal, right-aligned in 7 (`      0`); only 0 was seen |
| 46-50 | ` SECS` |
| | CR LF |

- Before the first row: one empty line (CR LF) after the echo of the command. After the last row: the `@`.
- No RT program started: only the empty line (the same as an empty RTPROJ:DATA, `list-rt-commands-2026-12-09.md`
  section 3).
- `LIST-RT-ACCOUNT TERMINAL`: the same; the parameter is not read (no question, no file).
- The rows came in the order DMASRV, DMAFR. The carve of 122403B walks the RT descriptions from 14773B in steps
  of 26B (index * 26B + 14773B, cells 122575B, 122576B) up to the count in 004221B and reads the file block each
  accounted description points at; here file order and description order are the same, so which one decides the
  order was not told apart.
- `RT DMASRV` was run and the list read 5 s later: still `0 SECS` (START-ACCOUNTING was not answered, so the
  accounting clock was not running; nonzero times were not produced).
- START-ACCOUNTING with no ACCOUNTS:DATA asked `NUMBER OF ACCOUNTS BEFORE WARNING: `, `MAXIMUM NUMBER OF
  ACCOUNTS: `, `BACKGROUND :`; empty answers gave `ILLEGAL PARAMETER` (ACC1). Not followed further.

## 4. Other accounting output a user can see

On this pack, none: ACCOUNTING-SERVICE-PROGRAM and ACCRT are not on it (ACCRT has an RT description, 12377B,
PASSIVE, P 0). LIST-RT-ACCOUNT is the only accounting report SINTRAN III itself prints. The service program's
reports (LIST-RT-PROJECT, PRINT-ACCUMULATED-ACCOUNTS, ...) are described in ND-10315B section 3.7 and not measured.

## 5. START-RT-ACCOUNT and STOP-RT-ACCOUNT without a usable RTPROJ:DATA, and STOP's messages (ACC3)

`tools/image/lane2-commands/ACC3.cmds`, SYSTEM on terminal 1. Two files put with `LANE2_FILES`: RTPZ:DATA (one
block of 12 zero words: count 0) and RTPF:DATA (ACC2's five blocks), each renamed to RTPROJ:DATA in turn.
"(empty line)" is CR LF alone.

| Command and file | Printed after the echo |
|---|---|
| START and STOP DMASRV, no RTPROJ:DATA | (empty line), `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME`, (empty line), `@` |
| START and STOP DMASRV, `CREATE-FILE RTPROJ:DATA,0` (0 pages) | (empty line), `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH PAGE`, (empty line), `@` |
| START and STOP DMASRV, count 0 | (empty line), `NO RT PROJECTS DEFINED`, `@` |
| `STOP-RT-ACCOUNT XMFIDO`, `NOSUCH`, `BAK01` (ACC2's file) | (empty line), `ILLEGAL RT REFERENCE`, `@` |
| `STOP-RT-ACCOUNT DMASL` (allowed range, not in the file) | (empty line), `RT PROG NOT IN FILE`, `@` |
| `STOP-RT-ACCOUNT`, empty answer | `RT PROGRAM:`, its line end, (empty line), `ILLEGAL RT REFERENCE`, `@` |
| `START-RT-ACCOUNT DMASRV,DMAFR` | (empty line), `@`; LIST-RT-ACCOUNT then lists DMASRV only |

So STOP's messages are START's, and a second parameter is not read.

## 6. Not measured

- A time other than 0: its width beyond 7 digits and whether it is seconds since the last dump (the manual).
- RT program names of 7 or more letters in column 28-38.
- What row order rules when the file order and the description order differ.
