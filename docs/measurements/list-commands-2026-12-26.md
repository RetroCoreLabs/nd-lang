# The LIST- commands: what ndmonlib builds, where it stops, what lane 2 has shown (2026-12-26)

Desk study by an AI session (NOTIS lane), with lane-2 results added in the last section. The sources are listed below.

- The command list is ndmonlib `metadata/sintran_commands.txt` (from HELP,,, on SINTRAN III VSX/500 L,
  2026-11-30). It has 27 LIST- commands.
- Built: the command has a row in the table in `src/support/mon_command_line.c` (ndmonlib 0ed24ff). The table
  says where the command can be typed from: PROMPT = the @ prompt, 70B / 317B = from a program through that
  MON call. Every name also appears in the generated table `mon_s3cp_cmdtable_gen.c`, which only matches the
  names.
- Stops: how many `no(...)` / `not_measured(...)` stops in `mon_command_line.c` and `mon_command.c` name the
  command in their text. LIST-RT-DESCRIPTION also stops through `rt_named`, on no name, on more than one
  parameter, and on a name that is only the start of a program's name. Those three are not counted.
- BUGS: the ndmonlib `docs/BUGS.md` sections whose text names the command.
- Used by: how many files in the shared test root (`~/sintranx-test/root`, read with the parity bit taken off)
  hold the command or a short form of it, such as LI-RT-DES. The search found only that the text is there, not
  that the program types it as a SINTRAN command. Several hits are the ND-500 monitor's or SEGMENTS/212.SEG's own
  command lists.
- Lane 2: how many pages under `docs/measurements/` and how many lane-2 transcripts in the MON-low folder name
  the command. A page that names a command has not necessarily measured it.

## LIST-RT-DESCRIPTION (first, as asked)

| Item | Finding |
|---|---|
| Built | PROMPT only (`run_list_rt_description`). Not built from a MODE file through 70B. |
| What is built | The PASSIVE screen of a program RT has never started, with RTOFF (RTL4, COSPO). |
| Stopped by name | A program RT has started ("not built", M74). No name. More than one parameter. Only the start of a name. |
| BUGS | M74 (open), M77, M78, M161, M164 |
| Used by | ACCRT-F00 (its own LIST-RT-DESCRIPTION &lt;RT-name&gt; command), SEGMENTS/212.SEG, ND-500-MON-J |
| Lane 2 has shown | RTL3, RTL4, RTL6 (rt-commands-lane2-2026-12-06.md, rt-start-lane2-2026-12-06.md): the passive screen and the form after a program ended. COSPO RTOFF (operator-available-schedule-2026-12-09.md). An unknown name gives ILLEGAL PARAMETER. |
| Not measured | A program that is running or waiting (RTWAIT, IO-WAIT, READY, in the time queue): its wait-state words, IN TIME QUEUE, the RESERVED and DATAFIELDS lines. When LAST STARTED changes from basic time units to seconds. No name. The start of a name. Two parameters. |
| Lane-2 row | `tools/image/lane2-commands/LRTD1.cmds` (new). |

## All 27, ordered by "used by"

| Command | Built | Stops | BUGS | Used by | Lane-2 pages / transcripts |
|---|---|---|---|---|---|
| LIST-FILES | PROMPT, programs, 317B | 12 | M46 M48 M57 M61 M90 M91 M96-M99 M119 M156 M178 M184 M204 M221 M229 | 43 | 48 / 37 |
| LIST-USERS | PROMPT, 70B | 1 | M57 M60 M177 | 14 | 9 / 8 |
| LIST-DIRECTORIES-ENTERED | PROMPT, 70B | 6 | M140 M202 M207 M223 | 9 | 23 / 22 |
| LIST-OPEN-FILES | PROMPT | 3 | M44 M97 M98 M162 M169 M215 M219 | 8 | 16 / 30 |
| LIST-TITLE | **no row** | - | - | 6 | 4 / 0 |
| LIST-TERMINATION-HANDLING | PROMPT, 70B | 13 | - | 6 | 9 / 12 |
| LIST-REENTRANT | PROMPT | 3 | M63 M192 M210 | 6 | 24 / 14 |
| LIST-SEGMENT | **no row** | - | M158 M160 M181 | 5 | 11 / 1 |
| LIST-DEVICE | **no row** | - | M98 | 4 | 5 / 0 |
| LIST-TIME-QUEUE | PROMPT | 3 | M171 | 3 | 4 / 0 |
| LIST-RTOPEN-FILES | PROMPT, 70B | 6 | M179 | 3 | 4 / 0 |
| LIST-RT-DESCRIPTION | PROMPT | 1 (+3 in rt_named) | M74 M77 M78 M161 M164 | 3 | 41 / 1 |
| LIST-EXECUTION-QUEUE | **no row** | - | - | 3 | 3 / 0 |
| LIST-SPOOLING-QUEUE | **no row** | - | M145 | 2 | 4 / 0 |
| LIST-SPOOLING-FORM | **no row** | - | - | 2 | 2 / 0 |
| LIST-RT-PROGRAMS | PROMPT | 0 (2 by snprintf) | M106 | 2 | 11 / 0 |
| LIST-RT-ACCOUNT | PROMPT | 0 (1 by snprintf) | M106 | 2 | 6 / 0 |
| LIST-INITIAL-COMMANDS | PROMPT | 2 | - | 2 | 6 / 0 |
| LIST-FRIENDS | PROMPT | 2 | M102 | 2 | 7 / 0 |
| LIST-BATCH-QUEUE | PROMPT | 2 | - | 2 | 6 / 0 |
| LIST-BATCH-PROCESS | PROMPT | 0 | M97 M99 | 2 | 12 / 273 |
| LIST-MASS-STORAGE-UNITS | 70B only | 8 | - | 1 | 3 / 2 |
| LIST-SERVERS | PROMPT | 0 | M61 M106 | 0 | 6 / 0 |
| LIST-REMOTE-QUEUE | **no row** | - | - | 0 | 2 / 0 |
| LIST-DEVICE-FUNCTIONS | **no row** | - | - | 0 | 3 / 0 |
| LIST-DEFAULT-SUBSYSTEM | **no row** | - | - | 0 | 2 / 0 |
| LIST-ALL-OPEN-FILES | **no row** | - | - | 0 | 3 / 0 |

Ten commands have no row: LIST-TITLE, LIST-SEGMENT, LIST-DEVICE, LIST-EXECUTION-QUEUE, LIST-SPOOLING-QUEUE,
LIST-SPOOLING-FORM, LIST-REMOTE-QUEUE, LIST-DEVICE-FUNCTIONS, LIST-DEFAULT-SUBSYSTEM and LIST-ALL-OPEN-FILES.
What sintranx does when one is typed was not run here. NOT VALIDATED.
The lane-2 row for them is `tools/image/lane2-commands/LST1.cmds`.

LIST-BATCH-PROCESS has 273 transcript hits because every batch run in the MON-low folder lists it. That count is
not a measure of how often it has been measured.

## The five largest gaps

Gaps 1, 2 and 5 now have real output on lane 2 (boots 191 and 192, the last section). ndmonlib does not have it
yet.

1. LIST-RT-DESCRIPTION of a started program (running or waiting), and its no-name, partial-name and
   two-parameter forms. Built at the prompt only; nothing through 70B. Row LRTD1.
2. LIST-TITLE, LIST-SEGMENT and LIST-DEVICE have no row at all, yet installers and tools name them (6, 5 and 4
   files). Row LST1.
3. LIST-TERMINATION-HANDLING has the most stops (13), and six installers use it (UE-INST-C07, INST-BASY-I05,
   INSTALL-ADA-A00, INSTALL-TLX-B01, XMSG-IN-L03, COS-BAS-IN-E04). Boot 170 measures one form.
4. LIST-FILES, the most used (43 files), still has 12 stops: a version to a file, other than a name and two
   empty fields through 317B, an ND-100 program without an output file, entered directories.
5. LIST-EXECUTION-QUEUE, LIST-SPOOLING-QUEUE and LIST-SPOOLING-FORM have no row (3, 2 and 2 files, the ND-500
   monitor among them). Row LST1.

## Measured on lane 2: boots 191 (LRTD1) and 192 (LST1), 2026-12-26

SINTRAN III VSX/500 L on nd100x, a copy of the base8 pack, user SYSTEM on terminal 1. The transcripts are
`b191-transcript.txt` and `b192-transcript.txt` in the MON-low lane's keep folder.

### LIST-RT-DESCRIPTION (boot 191)

| Typed | Lane 2 printed | ndmonlib 0ed24ff |
|---|---|---|
| `LIST-RT-DESCRIPTION` | asks `RT-PROGRAM (NAME OR ADDRESS (OCT)): `; the name typed there gives the same screen | stops: no name |
| `LIST-RT-DESCRIPTION XMF` (the start of XMFIDO) | empty line, `ILLEGAL PARAMETER`, empty line | stops: the start of a name |
| `LIST-RT-DESCRIPTION XMFIDO,X` | the XMFIDO screen; the second parameter is passed over | stops: more than one parameter |
| `LIST-RT-DES XMFIDO` | the XMFIDO screen | the short form is matched |
| XMFIDO, BCH01, DUMMY, BAK01, TIMRT, NKSERV (started programs) | the screens below | stops: a program RT has started |
| SPRT9 (never started, RTOFF) | the PASSIVE screen with RTOFF; INITIAL segment 1 is 411B but ACTUAL is 0B | built; an INITIAL different from ACTUAL not checked in the code |

What the started screens add, as lane 2 printed them:

- A time-queue line before the state line: `IN TIME QUEUE, TIME LEFT:    58 SECS`, `... 1 MINS   19 SECS`,
  `...     5 BASIC TIME UNITS`, and for TIMRT a second line `               INTERVAL :     1 SECS`.
- State words in the state line: `ACTIVE`, `PASSIVE`, `I/O-WAIT`, `RTWT`, `INTV`, `TMOUT`.
- Background programs (BAK01, BCH01): a `BACKGROUND PROGRAM` line first; ` TIMESLICED` at the end of the heading;
  `  CLASS:   1B` after the INITIAL line; `   LAST STARTED:    32 SECS` after START ADDRESS; CPU time in `SECS`.
- A `RESERVED   DATAFIELDS  LOGICAL UNIT        FIRST WAITING` table with one line per reserved unit
  (for example `               72603B    1237B  INPUT      `). NKSERV's two lines have a datafield and no unit.
- NKSERV shows ACTUAL APIT 11B against INITIAL 7B.

### The commands with no row (boot 192)

| Typed | Lane 2 printed |
|---|---|
| `LIST-TITLE` | the title block as printed at start-up (version, configuration, generation, revision, CPU type and number, generated date), then `@` with no empty line |
| `LIST-SEGMENT`, empty answer | asks `SEGMENT (NAME OR NUMBER (OCT)): `, then `ILLEGAL SEGMENT NUMBER` |
| `LIST-SEGMENT 1` | `FIRST PAGE:         0B LENGTH:        376B`, `SEGMENT FILE:       0B MASS. ADR:       0B`, `WPM RPM FPM RING1 ` |
| `LIST-DEVICE`, empty answer | asks `LOGICAL UNIT NUMBER: `, then `INPUT/OUTPUT(0 OR 1): `; the text `LIST-DEVICE TERMINAL` typed at that question gave `ILLEGAL PARAMETER` |
| `LIST-EXECUTION-QUEUE` | one program name per line (RTRFA, XROUT, 5SWAP, BAK01, ERS3WD, BCH01, DUMMY), then an empty line; it asks nothing |
| `LIST-SPOOLING-QUEUE`, empty answer | asks `PERIPHERAL FILE NAME: `, then `AMBIGUOUS FILE NAME` |
| `LIST-SPOOLING-FORM`, empty answer | the same as LIST-SPOOLING-QUEUE |
| `LIST-DEVICE-FUNCTIONS`, empty answer | asks `COMMAND: `, then `OUTPUT FILE: `; the text `LIST-DEFAULT-SUBSYSTEM` typed there gave `TOO LONG PARAMETER` |
| `LIST-REMOTE-QUEUE`, empty answer | asks `REMOTE COMPUTER: `, then `AMBIGUOUS FILE NAME` |
| `LIST-ALL-OPEN-FILES`, empty answer | asks `DIRECTORY NAME: `, then `OUTPUT FILE: `; `LOGOUT` typed there gave `NO SUCH FILE NAME` |

The row gave too few empty answers for LIST-DEVICE, LIST-DEVICE-FUNCTIONS and LIST-ALL-OPEN-FILES, so the next
command was taken as the answer. So LIST-DEVICE TERMINAL and LIST-DEFAULT-SUBSYSTEM were not measured as commands,
and what the three print after all their questions is not known. Row `tools/image/lane2-commands/LST2.cmds`
measures them again.

### Boot 211 (LST2)

| Typed | Lane 2 printed |
|---|---|
| `LIST-DEVICE TERMINAL` | empty line, `ILLEGAL PARAMETER` |
| `LIST-DEVICE 1,1`, `LIST-DEVICE 1,0`, and `LIST-DEVICE` answered `1`, `1` | `RESERVED BY: BAK01` |
| `LIST-DEFAULT-SUBSYSTEM` | asks `OUTPUT FILE: `; the text `LIST-DEVICE-FUNCTIONS` typed there gave `TOO LONG PARAMETER` |
| `LIST-ALL-OPEN-FILES`, an empty directory name, output `TERMINAL` | `Term no 1:     (PACK-ONE:SCRATCH)SCRATCH01:DATA;1` |
| `LIST-ALL-OPEN-FILES SYSTEM,TERMINAL` | nothing, then `@` |
| `LIST-SEGMENT 0` | `ILLEGAL SEGMENT NUMBER` |
| `LIST-SEGMENT 1,X` | the same as `LIST-SEGMENT 1`; the second parameter is passed over |
| `LIST-TITLE X` | the title block; the parameter is passed over |

The row was short of one answer again. LIST-DEFAULT-SUBSYSTEM asks for an output file, so LIST-DEVICE-FUNCTIONS was
typed as that answer and has still not been run as a command with both of its questions (`COMMAND: `,
`OUTPUT FILE: `) answered. The two lines after it (an empty line, `TERMINAL`) went to the @ prompt. Not measured
yet: LIST-DEFAULT-SUBSYSTEM's output, and LIST-DEVICE-FUNCTIONS's output.
