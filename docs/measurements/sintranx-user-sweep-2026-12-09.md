# sintranx used as its owner uses it: console sweep (2026-12-09)

What was run: sintranx master `fbe0db6` working tree (with another session's ndmonlib pin change, not yet
committed at build time), Release build in a scratch folder, headless (SDL dummy video), logged in as
SYSTEM. Every check typed at the `@` prompt through the MCP server and read the terminal. Each sintranx ran
on a private copy of the owner's test root (822 files in SYSTEM). Done by an AI session; no real ND hardware.

The checks are now ctest entries in sintranx (`src/tests/test_console_sweep.py`, sintranx commit
`a2e6777`): `console_programs`, `console_commands`, `console_everyday`, `console_mode`, `console_desktop`,
label `console_sweep`. They are registered only with `-DSX_CONSOLE_ROOT=<a SINTRAN root>`; CI does not set
it, so CI never runs them. A fault keeps an entry red.

Not covered by this sweep: CONNECT-TO / COPY-FILE / LIST-FILES between two linked sintranx, chat, and
ssh/telnet log-in. Those are covered only by the existing `link_app`, `chat_app` and `ssh_app` entries;
nothing new was added for them here.

## 1. Programs (788: 532 :PROG typed as NAME, 241 as NAME:BPUN, 15 as NAME:DOM)

| Result | Programs |
|---|---|
| stopped | 405 |
| still running after 6 s with text on the screen (needs input) | 169 |
| no output at all, still running after 20 s (hang or silent wait - not told apart) | 121 |
| ended | 90 (48 of them with an error text on the screen) |
| the terminal closed during the program | 2 (BA-SEG1-D03, DMAC-1915E) |
| typed name is a command | 1 (CLEAR-DEVICE: "not in sintranx yet") |

Ranked causes (programs each blocks; one exact example):

| # | Cause | Programs | Example |
|---|---|---|---|
| 1 | Loader: the program file is not loaded (Could not load :PROG / BPUN / Bank n; a BPUN with an empty preamble or one that does not start by itself). Whether the files in the root are short or the loader is wrong is NOT VALIDATED. | 124 | `ASSEMBLER-500`: Could not load :PROG '.../SYSTEM/ASSEMBLER-500.PROG' - not running. Bank1 needs words 000000B to 070655B; the file ends at word 050000B |
| 2 | No output, still running after 20 s | 121 | `BG-PR1-EN-C04`, `STAR-TREK`, `PLANC-100-A-I01`, `TPE-MON-100-B00`, `WP-EDITOR-M07` |
| 3 | MON call with no ND-100 calling form in ndmonlib's YAML (23 calls: 57B 28, 220B 11, 317B 9, 60B 7, 254B 6, 347B 5, 327B 5, 152B 4, 250B 3, 274B/134B/140B/237B/315B 2 each, 217B/205B/331B/325B/54B/342B/334B/67B/212B 1 each) | 97 | `210636C00-IN-EN`: [STOP] MON 57B: no ND-100 calling form (no calling.nd100 block in its YAML) |
| 4 | nd100x stops at a "privileged instruction" (35 different words; 164303B 27, 143622B 9, 150401B 7, 160000B 5, 164306B 5). Whether these really are privileged on the ND-100 is NOT VALIDATED. | 94 | `100-ERRCOR-2339B:BPUN`: [STOP] privileged instruction 164303B at P=004555B |
| 5 | Ended with NO SUCH SEGMENT NAME | 20 | `BG-PR0-EN-C04` |
| 6 | 44B GetUserEntry: USERS.JSON of the root has no `ndfs.enter_count` for SYSTEM | 20 | `CONNECT-TO`: [STOP] GetUserEntry (44B): the entry of SYSTEM cannot be given: USERS.JSON: ndfs.enter_count of user SYSTEM is not there |
| 7 | Ended with NO SUCH FILE NAME (a file the program opens is not in the root) | 17 | `ACC-S-32-203900A` |
| 8 | 321B UEAdministrator function not measured | 13 | `MON321`: [STOP] UEAdministrator (321B) function 7 after a program that ended neither by 0B, 65B nor a user break: not measured (BUGS.md M42) |
| 9 | 200B XMSG function not built or not measured (XFSND, XFDMM, XFGET, XROUT cases) | 12 | `COS-XFTRA-D00`: [STOP] 200B XMSGFunction: function XFSND (T 003014B, A 050133B, D 000014B, X 000001B) is not built (BUGS.md M59) |
| 10 | 70B CallCommand: command not carried out or not measured (ENABLE-ESCAPE-FUNCTION, TERMINAL-MODE, HOLD, COPY-FILE, a program name) | 11 | `ADVENTURE`: [STOP] CallCommand (70B) from an ND-100 program: 'SABLE-ESC-FUNC' names no command, and this frontend starts no programs |
| 11 | Ended with another error text | 11 | `AD-PROD-C00`: NO ROUTINEERROR HANDLER, ERRETURN=000056B |
| 12 | ERROR 24 ILLEGAL INSTRUCTION | 9 | `COS-FA-SERV-F03`: ERROR 24 AT 74075; ILLEGAL INSTRUCTION |
| 13 | 343B Configuration function 2B index 22B (a live count) not carried out | 6 | `S3-CONFIG-C00` |
| 14 | MON 151B: YAML has an ND-100 block, the handler no work part | 5 | `X25-LTEST-C00` |
| 15 | 122B ReserveResource device/part/flag not measured | 3 | `BACKUP-SERV-I05` |
| - | One each: 104B (2 cases), 221B start address + page count, 65B error 127252B, 306B on terminal not 1, 336B functions 2B and 100B, 260B, CreateFile page count (no ndfs.pages_reserved), FREE SEGMENT NOT FOUND (2) | 11 | `TCPIP-MONITOR`: [STOP] TerminalFunction (336B) from an ND-100 program: function 2B (array length 2) was not measured |

Fault in the MCP `run` tool: for 279 of the 405 stopped programs, `run` answered `program stopped: ` with an
empty reason; the reason was only on the screen and in the MON log. Example: `ADVENTURE`.

## 2. SINTRAN commands (252, from ndmonlib metadata/sintran_commands.txt)

Each typed as its full name and as an abbreviation (first two letters of each part); LIST-FILES and
COPY-FILE also with a remote name.

| Result (full name) | Commands |
|---|---|
| `<name>: not in sintranx yet` | 214 |
| `not done: <why>` (RT, ABORT, LIST-RT-DESCRIPTION, SET-ERROR-DEVICE, GET-ERROR-DEVICE, STOP-TADADM, TAKE-USER-SPACE, DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT, without parameters) | 9 |
| asks its first question (FILE NAME:, USER NAME:, ...) | 17 |
| works | 11 (LOGOUT, DATCL, RT-LOADER, BATCH, WHO-IS-ON, TIME-USED, CC, ENTER, LIST-REENTRANT, TADADM, START-TADADM) |
| NO SUCH COMMAND | 1 (COPY) |

Abbreviations: 78 answered AMBIGUOUS COMMAND (not counted as faults; lane 2 shows `LIST-F` is ambiguous too,
`sintran-commands-2026-11-30.md`).

Remote forms (no other system linked):
- `COPY-FILE "SWEEPR:SYMB",D100.(SYSTEM)X:SYMB`: `COPY-FILE: not done: COPY-FILE answer 17 for the source has no measured text`.
- `LIST-FILES D100.(SYSTEM)`: asks OUTPUT FILE: (left by ESC; the answer after it not recorded).

The command answers were not compared byte for byte with lane 2 in this sweep.

## 3. Everyday use: 15 checks, no fault

Log-in as SYSTEM; WHO-IS-ON; LIST-FILES with RETURN at both questions; CREATE-FILE, COPY-FILE to a new
quoted name, RENAME-FILE, DELETE-FILE, each confirmed by LIST-FILES; `li-fi`; `li` gives AMBIGUOUS COMMAND;
a wrong command gives `"XYZZY-NONSENSE"` / NO SUCH FILE NAME; `LIST-FILES (SYSTEM),TERMINAL` lists all files
(no paging; whether real SINTRAN pages here is not measured); ESC during it, then WHO-IS-ON works; two lines
typed ahead both run; a second terminal sees the first one's file. LOGOUT at `@` of a desktop terminal left
the session `ending` (recorded only, no measured answer to compare).

## 4. MODE files: all 8 in the root abort

`MODE <name>:MODE,,` (the form used on lane 2) on each. Every one ends in `*** BATCH JOB ABORTED ***`. Lines
that failed, per file:

| MODE file | Lines that failed |
|---|---|
| COS-COSP-VSX-E02 | CC: not done (more or longer parameters than measured); STOP-SPOOLING, SET-PERIPHERAL-FILE, HOLD: not in sintranx yet; ILLEGAL PARAMETER; RT-LOADER CHANGE-RT-DESCRIPTION not measured; ILLEGAL COMMAND |
| COS-DEF-PRIN-E02 | program name: not done (a user that is not there); ILLEGAL COMMAND |
| COS-FA-SERV-E04 | SET-AVAILABLE, HOLD: not in sintranx yet; ILLEGAL PARAMETER; NO SUCH FILE NAME; ILLEGAL COMMAND |
| COS-FAU-VSX-E03 | ILLEGAL PARAMETER; SCHEDULE: not in sintranx yet; RT-LOADER empty line at * not measured; ILLEGAL COMMAND |
| COS-FSART-E02 | ILLEGAL PARAMETER; SCHEDULE: not in sintranx yet; RT-LOADER DELETE-PROGRAM not built; ILLEGAL COMMAND |
| COS-HENT-E04 | CC: not done; OPERATOR, DELETE-REENTRANT, DEFINE-REENTRANT-PROGRAM: not in sintranx yet; DUMP-PROGRAM-REENTRANT not done; nested MODE of (COSMOS-BASIC)COS-XFTRA-E:MODE: NO SUCH FILE NAME |
| COS-START-E04 | CC: not done; OPERATOR, RTON, START-SPOOLING: not in sintranx yet; ILLEGAL PARAMETER; nested MODE: NO SUCH FILE NAME |
| COS-XFTRA-E02 | ILLEGAL PARAMETER; SCHEDULE: not in sintranx yet; RT-LOADER CLEAR-SEGMENT not built; ILLEGAL COMMAND |

## 5. Desktop: start menu, 16 checks, no fault

Each start menu row that opens a window (New terminal, File browser, Text editor, Window demo, Drawing demo,
Task manager, Services, Users, Virtual machines, Keyboard keys, Key list) opened one; two terminals each
answer WHO-IS-ON; the task list names them; the services list answers (SSH, FASERV). Only window opening was
checked, not what is inside each tool.

## 6. Ranked over everything (how much each cause blocks)

| # | Cause | Blocks | BUGS |
|---|---|---|---|
| 1 | Commands answer `not in sintranx yet` | 214 commands, plus lines in all 8 MODE files | NEW (sintranx BUGS says this is the planned answer for a command not built) |
| 2 | Program file not loaded / no start address | 124 programs | NEW |
| 3 | No output, still running after 20 s | 121 programs | NEW |
| 4 | MON call with no ND-100 calling form (23 calls) | 97 programs | NEW (the 214B/336B cases were S-entries and are fixed) |
| 5 | Privileged-instruction stop in nd100x | 94 programs | NEW |
| 6 | `run` tool gives an empty stop reason | 279 stops | NEW |
| 7 | NO SUCH SEGMENT NAME | 20 programs | S50 |
| 8 | 44B: no `ndfs.enter_count` for SYSTEM in USERS.JSON | 20 programs | NEW |
| 9 | Ended with NO SUCH FILE NAME | 17 programs | NEW |
| 10 | 321B functions not measured | 13 programs | M42 (function 7) |
| 11 | 200B XMSG functions | 12 programs | M59 |
| 12 | 70B CallCommand cases | 11 programs | NEW |
| 13 | ERROR 24 ILLEGAL INSTRUCTION | 9 programs | NEW |
| 14 | `not done` without parameters (RT, ABORT, ...) | 9 commands | NEW |
| 15 | MODE files: every one aborts (ILLEGAL PARAMETER / ILLEGAL COMMAND after the missing commands) | 8 MODE files | NEW |
| 16 | 343B function 2B index 22B | 6 programs | M67 |
