# Owner-style test of sintranx, 2026-12-13

sintranx was used the way the owner uses it. Commands were typed at the @ prompt and into the
programs, and the desktop windows were opened through the program's own MCP server. Every line
typed and every answer is below.

## Setup

- sintranx master `cfce808`, a Debug build from the sintranx checkout. Its submodule working trees
  were ndmonlib `1edacad` and nd100x `2ce260f`. These are newer than the pins in the commit
  (`6cdec23` / `ec20c43`), and the checkout was not changed to the pinned commits.
- The root was a copy of the owner's test root (`~/sintranx-test/root`), taken before that root was
  cut down to one set of programs. It still held several versions of many programs (J, K, L, M).
- The program ran headless (SDL dummy video driver) on its own MCP port, logged in as SYSTEM. One
  new terminal window was used per program.
- The first run of the copy kept the owner's XMSG link to the D100. It was stopped, and the link
  was removed from the copy's `SINTRANX/settings/XMSG.json`. All the XMSG results below come from
  the copy with no link, except where a row says otherwise.
- Lane 2 (real SINTRAN III on nd100x) was not run for any row. "Real SINTRAN" in the table is
  therefore not checked, unless the row says it is.

## Ranked table (what blocks the owner most first)

| # | Input | Output | Owner | Real SINTRAN |
|---|---|---|---|---|
| 1 | `XMSG-COMMAND-J00`, then `LIST-SYSTEMS` (the owner's case) | `*- WARNING: You can now bypass system protection mechanisms -*` / `[STOP] 200B XMSGFunction: function XFSIN (T 000020B, A 000000B, D 000047B, X 000003B) is not built` / `[STOP] at P=061010 ...` | ndmonlib XMSG (200B XFSIN); sintranx BUGS S93 | not run |
| 2 | `XMSG-COMMAND-L03` or `XMSG-COMMAND` (210373M), then `LIST-SYSTEMS`, on a root with no link | the same XFSIN stop (P=072366 for L03, P=072314 for M) | ndmonlib XMSG; S93 | not run |
| 3 | `LIST-PORTS` in all three XMSG-COMMAND versions | the same XFSIN stop | ndmonlib XMSG; S93 | not run |
| 4 | L03 / M `LIST-SYSTEMS` with the owner's D100 link in XMSG.json | only `List-Systems` and an empty line. The Network window showed D100 number 100 under "Remote systems (XROUT)" at the same time, so the list should not have been empty | ndmonlib XMSG | not run |
| 5 | as GUEST: `CONNECT-TO NOSUCH` | `[STOP] GetUserEntry (44B): the entry of GUEST cannot be given: USERS.JSON: ndfs.enter_count of user GUEST is not there` | the owner root's USERS.JSON: GUEST and 9 more users have no `ndfs.*` keys. ndmonlib 44B stops instead of answering | not run |
| 6 | `CONNECT-TO`, then ESCAPE at `C-T:` | `[STOP] InByte (1B) device 0: ESCAPE while MONED read the line with a user escape handler (300B) on: not measured` | ndmonlib (1B / MONED) | not run |
| 7 | `TERMINAL-STATUS` | `TERMINAL-STATUS: not in sintranx yet` | sintranx / ndmonlib commands; sintranx BUGS S94 | a SINTRAN command |
| 8 | `LOGOUT` at @ in one terminal window | the window closes, and the desktop dialog "SINTRAN: Log out" opens ("Still running: CONNECT-TO.PROG, ... Unsaved text in them is lost.", [Log out anyway] [Cancel]) | sintranx core; the owner must decide whether this is right | - |
| 9 | a name too long at @ (`LIST-REMOTE-NAMES`, typed after a program had stopped) | `program name: not done: a file name longer than 16 characters (not measured)`. These are internal words in what the user sees | sintranx / ndmonlib | not run |
| 10 | starting the program at @: 4 programs (ECHOUD, FINGER, ECHOMA, ECHOPL) | `MON 347B from an ND-100 program is not built` | ndmonlib | not run |
| 11 | starting the program at @: COS-XFTRA-D00, COS-XFTRA-E02 / FTP-SERVER-B05 | `200B XMSGFunction: function XFSND is not built` / `function XFDMM is not built` | ndmonlib XMSG | not run |
| 12 | starting the program at @: 210636C00-IN-EN, COS-BAS-IN-E04 | `CallCommand (70B) ...: the command SET-TEMPORARY-FILE (line SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP") is not built here`, even though ndmonlib 1edacad builds SET-TEMPORARY-FILE at @ | ndmonlib 70B | not run |
| 13 | starting the program at @: BACKGAMMON / CASTLE / FILE-TEST-48, FILE-TEST-32 / FILE-TEST | 70B `HOLD 1,1` / `ENABLE-TERM-HAND B,,U` / `OPERATOR ...` not built / `'(PATCH-SINTRAN:SYSTEM)FILE-TEST-48' names no command, and this frontend starts no programs` | ndmonlib 70B | not run |
| 14 | starting the program at @: COS-FILE-TRA-E02, COS-FILE-TRANS / 210733C00-IN | 321B `with T other than 0 and 1 ... was not measured` / `function 7 after a program that ended neither by 0B, 65B nor a user break: not measured` | ndmonlib 321B | not run |
| 15 | starting the program at @, one program each | MON 60B from the ND-100 (DS-BS-500-D03); MON 205B (DEBUGGER); 217B on a scratch file (COS-FA-SERV-E04); 65B error 106160B (ER-S3WD-MANA-D01); 124B from a non-RT program (ENNS0-LNK) | ndmonlib | not run |
| 16 | `CLEAR-DEVICE` (the program) | `CLEAR-DEVICE: not in sintranx yet` | sintranx | not run |
| 17 | `ADVENTURE`, then ESCAPE at "Are you a wizard?" | only a line feed comes back, and the program goes on (no @) | not known: the program may turn ESCAPE off itself | not run |
| 18 | 67 programs (list below) | not back at @ after HELP, EXIT and 3 ESCAPEs | see the note below: the driver's answers do not fit these programs, so this is not yet a fault list | not run |
| 19 | 43 programs: `ERROR 24 AT n; PRIVILEGED INSTRUCTION`; 2 programs: `ILLEGAL INSTRUCTION` | (lists below) | not known: whether real SINTRAN gives the same from @ is NOT VALIDATED | not run |

Rows 1-4 are XMSG (sent to the XMSG lane), rows 5-6 and 10-15 are MON calls (MON lane), and rows
7-9 and 16 are sintranx core (core lane). That lane's round had ended, so they wait for its next
round. Rows 8 and "EXIT at @ closes the terminal window" are for the owner to decide.

## What worked (typed, answer as expected)

- At @: `WHO-IS-ON` (`===>     15  SYSTEM`), `DATCL` (` 11.49.23     13 DECEMBER   1996`, the
  30-year date shift), `LIST-USERS` with two empty answers (5 users listed),
  `LIST-FILES ,,TERMINAL`, `SET-TERMINAL-TYPE` (asks TERMINAL NUMBER:, TERMINAL TYPE:),
  `HELP` (asks COMMAND:).
- Files: `CREATE-FILE OWNTEST:SYMB,0`, `LIST-FILES OWNTEST,,TERMINAL`
  (`FILE 835 : (PACK-ONE:SYSTEM)OWNTEST:SYMB;1`), `COPY-FILE "OWNTEST2:SYMB",OWNTEST:SYMB`,
  `DELETE-FILE` of both. `COPY-FILE` to a name that does not exist yet and is not in quotes gives
  `NO SUCH FILE NAME`, as SINTRAN's rule says (a new destination must be in quotes).
- XMSG-COMMAND (all three) starts, prints its banner and `X-C:`. `?` lists the new commands,
  `EXIT` goes back to @. `LIST-ROUTES` and `LIST-REMOTE-NAMES` give `** Command not recognised **`
  (the program's own answer). As GUEST, `LIST-SYSTEMS` gives `** Command not recognised **`.
- CONNECT-TO with no name: banner and `C-T:`. With `NOSUCH`: `UNSUCCESSFUL CONNECT: Unknown remote
  system name NOSUCH`. With its own name `SINTRANX`: `Remote terminal access not running on SINTRANX`.
- Log-in as SYSTEM and as GUEST on the desktop; `WHO-IS-ON` as GUEST shows `===>     36  GUEST`.
- Desktop: every start menu row opened (File browser, Text editor, Window demo, Drawing demo, Task
  manager, Control Panel, Services, Users, Terminals, Network, Time & date, Inspector, Virtual
  machines, Desktop settings, Keyboard, Keyboard keys, Key list, SINTRAN help, Console) and was read
  through window_read. None of them showed an error. Their buttons were NOT tested beyond Terminals'
  "Set type" with empty fields. The start menu's own text says many commands are still "not yet"
  (SINTRAN help list).

## Coverage, and what this test does not show

- 266 of the 770 program names in SYSTEM were started. The sweep was stopped at the time limit.
  129 of the 266 showed no fault with the generic HELP / EXIT input.
- Row 18 is not a fault list yet. The driver typed HELP and EXIT to every program, and many of these
  programs wait for other answers (ACC-CONV-203904A asks `WAS PREVIOUS VERSION USED A-,B- OR
  C(81.11.13)-VERSION? (A/B/C)`, CONNECT-TO answers HELP with `COMMAND:`). The first sweep ran all
  programs on one terminal. A program that would not end took the next program names as its input,
  so those early results were thrown out, and each program then got a new terminal. Each of the 67
  needs to be read on its own.
- Version mix: the copy still held J/K programs against this L/M-level SINTRAN. XMSG-COMMAND-J00
  (row 1) is such a program. Rows 2-3 show that the same XFSIN stop also hits the L and M versions,
  so the fault is not only a version mix. Once the owner's root holds one set, the sweep must be run
  again on it.

## Programs per class (sweep)

- Not back at @ (row 18): ACC-CONV-203904A, ACC-S-32-203900A, ACC-S-48-203899B, ACCOUN-SERV-PROG,
  ACCOUNTS-2183A, ACCRT-203074C, ACCRT-F00, AD-PROD-C00, ADA-INST-DD-A00, ASSEMBLER-500, BA-SEG1-D03,
  BA-SEG1-D04, BACKUP-SERV-H01, BACKUP-SERV-H04, BEREGNING, BG-UI0-EN-C04, BG-UI1-EN-C04, BG-PR1-EN-C04,
  BG-PR2-EN-C04, BG-PR3-EN-C04, BG-RAST-C04, BONDESJAKK, BRF-LINKER, BRF-LINKER-C01, COB-GEN-C00,
  CODE-COVERAGE, CONNECT-TO, CONNECT-TO-F03, COS-CONN-TO-E02, COS-CONN-TO-F03, COS-CONNECT-TO,
  COS-COSP-VSE-D00, COS-FAU-F03, COS-FAU-VSE1-D00, COS-FILE-TRA-F03, COS-FS-ADMIN-D00,
  COS-FS-ADMIN-E02, COS-FSART-E02, COS-SPOO-SER-D00, COS-SPOO-SER-F03, COS-SPOOL-SERVIC, DACBM,
  DATABASE-GENERAT, DCON, DEVTEST, DIGGER-32-NO, DRAW0-B04, DRAW1-B04, DRAW2-B04, DRAW3-B04,
  DS-SEG1-D03, DS-SEG2-D03, DS-SEG2-D04, DS-SERVICE-D03, DS-SERVICE-D04, F48-FMAC-1408D, FILE-MAN-NO
  and the rest of the 67 in the sweep data.
- PRIVILEGED INSTRUCTION (row 19), for example: 100-ERRCOR-2339B, 1158-SIMPL-2219A, COP-VERIFY-2035E,
  COP-VERIFY-H00, DS-BDSEG-D03, DS-BDSEG-D04, DS-DDSEG-D04, BRF-LINKER-B00, FLOPP-TO-WIN-E00,
  FLOPPY-MON-2010G, GREMS-2231G (43 in all).
- ILLEGAL INSTRUCTION: COS-FA-SERV-F03, F48MAC-1408D.
- The terminal closed by itself (the window was gone): DMAC-1915, DMAC-1915E.

## Repeatable test

sintranx `src/tests/test_owner_session_app.py` runs rows 1-3 and 7 and the cases under "What
worked". The rows that fail today are marked XFAIL with S93 / S94. An XFAIL case that starts to
pass makes the test fail as XPASS, so the mark gets taken away by hand. The test is NOT RUN (code
77) when SX_ND_SYSTEM_DIR does not name a folder holding XMSG-COMMAND-J00, XMSG-COMMAND-L03,
XMSG-COMMAND and CONNECT-TO. The run on 2026-12-13 gave 17 of 17 as expected (10 PASS, 7 XFAIL).
