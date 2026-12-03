# The @ prompt of SINTRAN III: how a line is cut, what is asked, what is answered

Measured 2026-12-02 on lane 2: SINTRAN III VSX/500 L on the nd100x emulator (binary built from 4bdcf3f) with its
ND-5000, on a private copy of the image, user LANE2 unless SYSTEM is named. Both emulators; no real ND hardware. Read by
ndmonlib `src/support/mon_command_line.c` (`mon_command_line.h`); test `command_line`.

"Empty line" is CR LF alone. Where nothing is said, the command prints nothing when it is done.

## 1. Cutting

- The name and the parameters are separated by one comma or by spaces: `CQ5:DATA, 0`, `CFB:DATA 0` and `CQ5 ,0` work.
- `CREATE-FILE ,` has an empty first parameter. An answer is cut the same way as the line. Lower case is capitals.
- `NAME,` (a comma at the end) asks for the second parameter in LIST-FILES, CREATE-FILE, LIST-USERS and RENAME-FILE, not in
  HELP, MODE, SET- and GET-TERMINAL-TYPE.
- `,,` in LIST-FILES: empty line, NO SUCH FILE NAME; in LIST-USERS and HELP it lists.

## 2. Commands

| Command | Questions | Answers |
|---|---|---|
| CREATE-FILE | `FILE NAME: `, `NUMBER OF PAGES: ` (empty = 0) | The number is looked at before the name. `CQ7:` and `CQ8:DATA;0` are made, `-X` is allowed, `CFE:DATA;2` makes ;2 and ;1. Refused after an empty line: FILE ALREADY EXISTS; ILLEGAL CHARACTER (`_`, quotes); TOO LONG PARAMETER (name over 16, type over 4); NOT DECIMAL NUMBER; NO SUCH USER NAME IN MAIN DIRECTORY; NOT DIRECTORY ACCESS (another user's); NO SPACE IN DEFAULT DIRECTORIES (a user with 0 pages reserved); NO MORE PAGES AVAILABLE FOR THIS USER (99999) |
| DELETE-FILE | - | Empty: NO SUCH FILE NAME. `:DATA` printed nothing and deleted a :DATA file. More parameters are passed over |
| RENAME-FILE | `FILE NAME: `, `NEW FILE NAME AND TYPE: ` | The old name's default type is :DATA and it may be shortened (`AB,XX:DATA` renamed ABCDEF:DATA, object index 0 kept). An empty new name: nothing printed. The same or an existing name: FILE ALREADY EXISTS. A new name with a user, quotes, `_` or `;1`: ILLEGAL CHARACTER; over 16: TOO LONG PARAMETER. `RV:DATA;1` as the old name and the own user name work; a new `:SYMB` keeps the name. An empty old name: AMBIGUOUS FILE NAME. A third parameter is passed over |
| SET-TERMINAL-TYPE, GET-TERMINAL-TYPE | `TERMINAL NUMBER: `, `TERMINAL TYPE: ` | Done: an empty line. GET: empty line, `TERMINAL TYPE:      53`. 65535 reads back as -1 (`  -    1`), 65536 as 0. No number: empty line, ILLEGAL PARAMETER, empty line (a bad terminal number asks no second question). No such terminal (0, -1, 5, 999): ILLEGAL PARAMETER with no empty lines. Terminal 39 set by LANE2: YOU ARE NOT AUTHORIZED TO DO THIS; GET of 39: 0. `,` is the own terminal |
| LIST-USERS | user name, output file | `USER n : PACK-ONE:NAME`, n decimal, in index order; a name may be shortened by its parts; a `PACK-ONE:` prefix works, another directory prints nothing; brackets and quotes: ILLEGAL CHARACTER |
| CREATE-USER | `USER NAME: ` | By LANE2: YOU ARE NOT AUTHORIZED TO DO THIS (after the question when the name is not given). By SYSTEM: USER ALREADY EXISTS; `_`, quotes, brackets: ILLEGAL CHARACTER; 20 characters: TOO LONG PARAMETER; `PACK-ONE:` works; more parameters are passed over. The new user has 0 of 0 pages, public NONE, friend and own RWACD, at most 256 files. An empty name made a user with no name (`USER 21 : PACK-ONE:`) |
| HELP | `COMMAND: `, `OUTPUT FILE: ` | Each line has a 10-character prefix: blank, `RT:       ` or `SYSTEM:   `; STOP-SYSTEM, RESTART-SYSTEM and COLD-START come twice; the full list ends with a line of 10 spaces; then always an empty line. `"CRE"` gives the full list; no match gives the empty line only; an output file that is not there: empty line, NO SUCH FILE NAME, empty line |
| LIST-FILES | (see `sintran-commands-2026-11-30.md`) | `:SYMB,TERMINAL` and `:PROG` list by type. A missing output file: NO SUCH FILE NAME; `"OUT2:SYMB"` makes it, with parity |
| RECOVER X | - | Starts a program |
| DATCL | - | The date line, with or without a parameter |
| CC | - | An empty line |
| TERMINAL-MODE N,N,N | - | An empty line |
| TIME-USED | - | Section 4 |
| WHO-IS-ON X, WHO-IS-ON , | - | The parameter is passed over |
| MODE | `INPUT FILE: `, `OUTPUT FILE: ` | Lines need `@`, spaces before and after it are allowed, blank lines too. A line without `@`: empty line, ILLEGAL COMMAND, ` *** BATCH JOB ABORTED ***`. A nested MODE works; a program reads the next lines; questions in a CR LF file read odd answers. Section 3 |

Another user's file renamed, deleted or created by SYSTEM: NOT DIRECTORY ACCESS.

## 3. MODE

A second round (2026-12-02, private packs, user LANE2 at the console; files put with ndtool).

- `INPUT FILE: ` then `OUTPUT FILE: `. Default types :MODE (M1 took M1:MODE) and :SYMB. No output file, `,,` or a space: the terminal; TERM is TERMINAL. A third
  parameter is passed over. `MODE ,TERMINAL` waits for its lines from the terminal.
- What is printed: CR LF; each line of the file as it stands and a CR, then CR LF, then what the command prints at the prompt (no `@` is added); at the end CR LF. To a file the
  same, even parity: `\r\n@CC ONE-SYMB\r\r\n\r\n@DATCL\r\r\n 09.35.00     16 DECEMBER   1988\r\n@CC LAST\r\r\n\r\n\r\n` (M1, MO1).
- A missing input or output file, and a refused output file (FILE ALREADY EXISTS, ILLEGAL CHARACTER IN PARAMETER, NOT WRITE ACCESS, NOT DIRECTORY ACCESS): empty line, the text,
  empty line; nothing is run. An existing output file is overwritten; quotes make a new one.
- A line without `@`: empty line, ILLEGAL COMMAND, ` *** BATCH JOB ABORTED ***`, empty line; the rest is not run. Blank lines are echoed and passed over, `@` alone gives an empty
  line. ` @DATCL` and `   @DATCL` run; `@ DATCL` and `@  DATCL` (a space after the `@`) print an empty line and do not run; `@datcl` runs.
- An error of a command (NO SUCH FILE NAME, AMBIGUOUS COMMAND, FILE ALREADY EXISTS, no such command) does not stop the job.
- A nested MODE runs, its output to the terminal or a file of its own, and the outer job goes on after it; an abort inside (a line without `@`, N5; `MODE NOSUCH,TERMINAL` in N6) ends the outer job too.
- Lines that end in LF only: the whole file is one line, nothing runs. CR only and CR LF both work; with CR LF a question reads the LF as its answer (CREATE-FILE: NOT DECIMAL
  NUMBER, then the next line is a command line without `@`). A last line with no line end is echoed but not run (N8). An empty file: two line ends.
- A program reads the next lines (BRF-LINKER-C01 took EXIT). At the end of the file inside a program (N4) the program ended and the prompt came.
- LOGOUT inside logs the terminal out.

Exact bytes (2026-12-03, Claude, lane 2, a fresh private pack; mode files MMA to MML and MP1 to MP8 put with even parity,
each job written to an output file and the file taken back; `tools/image/mode-probes/`, run with `lane2-commands.sh` and
`mode-probes/cmds*.txt`). Bit 7 cleared; `\r\n` CR LF:

| File | Lines (bytes) | Output file |
| --- | --- | --- |
| MMA | `@CC A\r \r @\r @ DATCL\r    @DATCL\r DATCL\r @CC NOT RUN\r` | `\r\n@CC A\r\r\n\r\n\r\r\n@\r\r\n\r\n@ DATCL\r\r\n\r\n   @DATCL\r\r\n` date line `DATCL\r\r\n\r\nILLEGAL COMMAND\r\n *** BATCH JOB ABORTED ***\r\n\r\n` |
| MMB | `@CC B\r @MODE C,"OC"\r @CC AFTER\r` (no file C) | `\r\n@CC B\r\r\n\r\n@MODE C,"OC"\r\r\n\r\nNO SUCH FILE NAME\r\n\r\n *** BATCH JOB ABORTED ***\r\n\r\n` |
| MMF | `@CC F\r @DATCL` (no CR at the end) | `\r\n@CC F\r\r\n\r\n@DATCL\r\n` |
| MMG | `@CC G\n @DATCL\n` | `\r\n@CC G@DATCL\r\n` |
| MMH | `@CC H\r\n @DATCL\r\n` | `\r\n@CC H\r\r\n\r\n@DATCL\r\r\n` date line `\r\n` |
| MMI | empty | `\r\n\r\n` |
| MMK | `@CC K\r @CREATE-FILE KQ:DATA\r 5\r @CC K END\r` | `\r\n@CC K\r\r\n\r\n@CREATE-FILE KQ:DATA\r\r\n\r\nNOT DECIMAL NUMBER\r\n5\r\r\n\r\nILLEGAL COMMAND\r\n *** BATCH JOB ABORTED ***\r\n\r\n` |
| MML | `@CC L\r @LIST-FILES NOSUCH,"OL2"\r @CC L END\r` | `\r\n@CC L\r\r\n\r\n@LIST-FILES NOSUCH,"OL2"\r\r\n@CC L END\r\r\n\r\n\r\n`, OL2 empty |
| MP1 | `@CC P1\r @CREATE-FILE PQ1:DATA\r @CC P1 END\r` | `...@CREATE-FILE PQ1:DATA\r\r\n\r\nNOT DECIMAL NUMBER\r\n@CC P1 END\r\r\n\r\n\r\n`, nothing made |
| MP2 | `@CREATE-FILE ZZZ:DATA,0\r @RENAME-FILE ZZZ:DATA\r @LIST-FILES ZZ\r` | no question, RENAME did nothing, `FILE 11 : (PACK-ONE:LANE2)ZZZ:DATA;1` |
| MP3 | `@CC P3\r @HELP DATCL\r @CC P3 END\r` | `...@HELP DATCL\r\r\nOUTPUT FILE: @CC P3 END\r\r\n\r\nNO SUCH FILE NAME\r\n\r\n\r\n` |
| MP4 | `@LIST-USERS LANE2\r` | no question, `USER 9 : PACK-ONE:LANE2` |
| MP5 | `@CREATE-FILE\r` | no question, `\r\nNOT DECIMAL NUMBER\r\n` |
| MP6 | `@CC P6\r @MODE MPI\r @CC P6 END\r` | `...@MODE MPI\r\r\nOUTPUT FILE: @CC P6 END\r\r\n\r\nNO SUCH FILE NAME\r\n\r\n *** BATCH JOB ABORTED ***\r\n\r\n` |
| MP7 | `@CREATE-FILE PQ7:DATA\r \r` | NOT DECIMAL NUMBER, then the empty line echoed `\r\r\n` |
| MP8 | `@CREATE-FILE PQ8:DATA,\r` | NOT DECIMAL NUMBER |

At the terminal (MODE MMA,TERMINAL; MMD; MP1; MP5) the same lines. `MODE MMA` (no comma) asked `OUTPUT FILE: `; `MODE MMI,  ` ran to the
terminal; `MODE NOSUCH,"OJ"`: empty line, NO SUCH FILE NAME, empty line, no OJ made.

Read: a job begins and ends with CR LF; each line is echoed as it stands without its LF bytes, then CR, then CR LF; a last line without CR
is echoed and not run; LF ends no line. Inside a job the file system's commands (CREATE-FILE, RENAME-FILE, LIST-FILES, LIST-USERS) ask
nothing: a missing parameter stays missing (CREATE-FILE: NOT DECIMAL NUMBER, where an empty answer at the prompt is 0); HELP and MODE
print their question and take the job's next line, echoed. A MODE that cannot open its file inside a job aborts the job.

nd500x's own MODE before 2026-12-03 (no `@`, `%` and `/` comments, blank lines skipped, LF as CR, no output file) was replaced by
ndmonlib's (`mon_mode.h`), owner's decision 2026-12-03.

## 4. TIME-USED and output files

TIME-USED: an empty line, ` ND-100 CPU TIME USED IS    1 SECS`, with an ND-500 program run also ` ND-500 CPU TIME USED IS    3 SECS`, then ` TIME LOGGED ON IS    6 MINS   37 SECS` (no MINS part
below one minute). A parameter is passed over. An ND-500 line is there only when the user has used it. Not built: ndmonlib keeps no CPU time of a user (114B gives elapsed time).

Output files of LIST-FILES, LIST-USERS and HELP (even parity, the lines as at the terminal; HELP without the empty line after its list, which the terminal gets): `"NEW:SYMB"` and `"NEW"` (type :SYMB)
make the file, an existing one is overwritten and cut (M1:MODE, the type given). Nothing found: an empty file. Refused, as at the terminal: a missing one NO SUCH FILE NAME; `"LF1:SYMB"` that is there
FILE ALREADY EXISTS; `"(SYSTEM)LF5:SYMB"` NOT DIRECTORY ACCESS; `(SYSTEM)MON-CALL-NAMES-A:DATA` NOT WRITE ACCESS; `"LF_6"` ILLEGAL CHARACTER IN PARAMETER; LINE-PRINTER NO SUCH LOGICAL UNIT; `""` printed
nothing. LIST-FILES makes the file before it looks at the file name (`"M1","NQ3:SYMB"`: ILLEGAL CHARACTER and an empty NQ3); LIST-USERS looks at the user first (`(X)`: no file).

## 5. Not built in ndmonlib

MODE (nd500x keeps its own), TIME-USED, a user with no name, `;2`, a peripheral as output file.
ndmonlib BUGS.md M57 has the list of the cases that stop by name.
