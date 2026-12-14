# Lane B round 8: APPEND-SPOOLING-FILE, LIST-DIRECTORIES-ENTERED, LOGOUT through 70B (2026-12-14)

Lane 2: SINTRAN III VSX/500 L on nd100x, probe `MPBT` (`tools/image/nd100-probes/MPBT.MAC`) through
`tools/image/lane2-nd100.sh`, as SYSTEM, the first program after the log-in, its own OUT-DIR under `~/lb8-work`,
LANE2_TELNET_PORT=auto. D T X loaded 1 2 3, A the text ending in an apostrophe. ndmonlib from its own folder,
built Debug and Release (-O3 -Werror) in `~/lb8-work`.

## 1. APPEND-SPOOLING-FILE (ndmonlib BUGS M145)

### What APPES does first (read in NDInsight `versions/L-VSX-500/re/006-S3FS.dis`)

| Address | What it is |
|---|---|
| 163235B | APPES; 163233B is a second entry that sets SSK first, so `,B 41` is 1 there and 0 here |
| 163263B-163267B | `,B 41` = 0: D = `,B 2`, A = DPFNA, JPL DLPAR 046233B; a failure jumps through 163441B |
| 044105B | DPFNA: the descriptor "SF" and the text `PERIPHERAL FILE NAME: '` (the words read as characters) |
| 044122B | DNUCO: "ID" and `NUMBER OF COPIES` |
| 046233B | DLPAR: checks the two descriptor characters (SA SU SF SS, ID IB, AL AO, X) as CLPAR does |
| 163270B | JPL REMCH 061451B |
| 163275B | JPL 165161B, the look-up of the peripheral file |
| 165161B | SPUSH frame, then 165217B: A = word 165276B (007772B), T = -1, JPL GFILI 057173B; a failure stores its error and returns through 165306B |
| 165233B-165241B | GDIRT 050124B, then ROBJE 055566B |
| 165243B-165252B | word 44 of the object entry: unless one of its two type bits is set, A = word 165304B = 000206B, the error code |

000206B is NOT PERIPHERAL FILE (ndmonlib `mon_error_text.c`). GFILI with T = -1 searches the own directory and
then SYSTEM's when the name has no `(USER)` (NDInsight `segments-ref/006-S3FS/GFILI-COMPLETE-CARVE.md`).
What 165307B does, the frame words, and everything APPES does after the look-up (the file to print, the copies,
the queue entry) were not read. Which type bit means what was not read either.

### Lane 2 (MPBT)

| Case | Text | Lane 2 |
|---|---|---|
| 01 02 05 08 | `CREATE-FILE QQT1:DATA,0`, `QQT2:SYMB,0`, `QQT3:DATA,0`, `QQT4:TEMP,0` | nothing printed, P+1 |
| 07 | `APP-SPOO QQTX QQT1:DATA,1,` (no file QQTX) | CR LF, NO SUCH FILE NAME, CR LF, P+1 |
| 03 | `APP-SPOO QQT2 QQT1:DATA,1,` (only QQT2:SYMB there) | CR LF, NOT PERIPHERAL FILE, CR LF, P+1 |
| 06 | `APP-SPOO QQT3 QQT1:DATA,1,` (only QQT3:DATA there) | CR LF, NO SUCH FILE NAME, CR LF, P+1 |
| 04 | `APP-SPOO HELP:PROG QQT1:DATA,1,` | CR LF, NO SUCH FILE NAME, CR LF, P+1 |

A D T X came back as loaded each time. So :SYMB is the type when none is given. Why HELP was not found on lane 2
in round 6: the pack has no HELP:SYMB, and no (SYSTEM)HELP:PROG either (`ndtool -t` of the run's pack lists only
`CONVERT-DOM-A03:HELP` and `LINKER-B01:HELP`); BUGS M145 said HELP:PROG was there, which was wrong.

Built in ndmonlib (the commit after 36b5304, see BUGS M145): the look-up and its two errors. A real peripheral or
spooling file (LINE-PRINTER asks `TEXT (TERMINATED WITH '): `, round 6), a user in the name, and a file found only
under SYSTEM for a user other than SYSTEM still stop by name.

## 2. LIST-DIRECTORIES-ENTERED with the file there (ndmonlib BUGS M140)

MPBT case 09, `LIST-DIRECTORIES-ENTERED 210337,QQT4:TEMP` after case 08 made the file: nothing printed, P+1,
A D T X as loaded. The file then held 4 bytes, 215B 012B 215B 012B (CR LF CR LF with even parity), taken off the
run's pack with `ndtool -x`. With the file missing it was NO SUCH FILE NAME (round 7, MPBR case 02). Built in
ndmonlib for a directory name that is no entered directory and no short form of one; an entered directory and the
terminal as output file stop by name.

The form UE-INST-C07 gives, an empty directory name (probe `MPBU`, SYSTEM, `~/lb8-work/pr-MPBU`):
`LIST-DIRECTORIES-ENTERED,,QQU1:TEMP` with no such file printed NO SUCH FILE NAME, P+1; after `CREATE-FILE
QQU1:TEMP,0` the same line printed nothing, P+1, and the file held 49 bytes (`ndtool -x`, kept as
`~/lb8-work/pr-MPBU/QQU1.TEMP`): CR LF CR LF, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, CR LF, even parity:
every entered directory, the same line ,TERMINAL gives. Not built: ndmonlib's directory record has no device name
and unit to make that line from; it stops by name (BUGS M140).

TERMINAL-STATUS (`TERM-STAT,,,,`) is not built: it needs every session's last command, CPU minutes and the
column OUT OF, which ndmonlib does not keep (BUGS M140).

## 3. LOGOUT through 70B (UE-LOGIN-C03)

Built in ndmonlib 36b5304 on the measurement of round 7 section 5: the same log-out as LOGOUT at the prompt
(that terminal only), the time line and --EXIT--, then the program ends and the call does not come back (test
test_sessions MPBS). sintranx run (sintranx 520a0d7 built in `~/lb8-work/build` against ndmonlib 5c1e69c, root
`~/lb8-work/root` without the `link` entry, MCP 5895, a new terminal, LOGOUT, ESCAPE, SYSTEM, then PMPBS;
`~/lb8-work/sx-mpbs.txt`): the bytes after PMPBS were `PMPBS` CR LF CR LF `000001: 07.28.59     14 DECEMBER   1996`
CR LF `--EXIT--` CR LF, then CR LF and `@`, and ESCAPE then gave only a bell. So ndmonlib logs the session out as
lane 2 does, but sintranx's shell (src/shell/shell.c, run_line after run_program, and program_said's CR LF) does
not see the log-out: it prints CR LF and @ and stays at the prompt. On lane 2 nothing came after --EXIT-- and
ESCAPE gave the header and ENTER. Open, for the sintranx shell.
