# Type-ahead: what SINTRAN III keeps that was typed before it was read (2026-12-09)

Measured by an AI session on lane 2: SINTRAN III VSX/500 L on nd100x, a private copy of the pack
(`tools/image/lane2-commands.sh`, work user LANE2, the console terminal, BAK01), and on sintranx
(headless, a copy of the sintranx test root, MCP port 5918, build of sintranx 9b8020f with ndmonlib 34b3bf7).
No real ND hardware was used.

Why: BUGS.md P42 says that in sintranx "a command typed right after start, before the `@`, is lost"
(once a `SET-TERMINAL-TYPE ,6` was not applied).

## 1. The programs

Assembled with the real MAC and linked with BRF-LINKER-C01 on lane 2 (`tools/image/lane2-nd100.sh`):

- **PTAH**: prints `B`, waits 20 seconds (MON 104B, list of TimeUnits 24B and UnitType 2), prints `E`, ends (MON 0).
- **PTARD**: as PTAH, but first reads one byte (MON 1B).

MON 2B and MON 104B came back at P+2 here (as in probe MONQV), so each is followed by `JMP *+1`. Without it
the next instruction was skipped (a first version printed `B` and then looped, or got ERROR 12 ILLEGAL TIME
PARAMETER).

The keys were typed with the `KEYS` lines of `lane2-commands.sh`: each line is typed at once, then the run waits
until the console has been quiet for 2 s. The console text below is nd100x's `session.log` (the console output
only, in order; no times).

## 2. Lane 2 (real SINTRAN III)

| Case | Typed | What SINTRAN III did |
|---|---|---|
| (a) one line while a program runs | `PTAH` RETURN, then `WHO-IS-ON` RETURN during the wait | `BE`, then `@WHO-IS-ON` and its answer: the line was kept and run at the next `@` |
| (d) two lines ahead | `PTAH`, then `SET-TERMINAL-TYPE,,6` RETURN `GET-TERMINAL-TYPE` RETURN | both run in order after `BE`: `@SET-TERMINAL-TYPE,,6`, `@GET-TERMINAL-TYPE`, `TERMINAL NUMBER:` (RETURN) `TERMINAL TYPE: 6` |
| (c) while a command prints / asks | `LIST-FILES (SYSTEM)` RETURN `WHO-IS-ON` RETURN in one go | the second line answered LIST-FILES' own question: `OUTPUT FILE: WHO-IS-ON`, `NO SUCH FILE NAME` |
| (b) right after log-in | ESCAPE, then `LANE2` RETURN RETURN `WHO-IS-ON` RETURN in one go | `PASSWORD:`, `OK`, `@WHO-IS-ON` and its answer: kept |
| (f) ESCAPE after a typed-ahead line | `PTAH`, `WHO-IS-ON` RETURN, ESCAPE (all during the wait) | `USER BREAK AT 6B`, `@`; WHO-IS-ON was never run and never echoed: the break threw the typed-ahead line away |
| (e) 300 characters, then RETURN | `PTAH`, then 300 `X` and RETURN | after `BE`: `@` and 72 `X`, no RETURN: the line ended only at the next RETURN typed later (`TOO LONG PARAMETER`) |
| (e) two lines of 40 | `PTAH`, then 40 `X` RETURN 40 `Y` RETURN | `@` 40 `X` (a whole line), then `@` 31 `Y` with no RETURN: 40 + 1 + 31 = 72 bytes kept |
| (e) 100 characters, no RETURN | `PTAH`, then 100 `Z` | `@` and 72 `Z` |

Measured:

- **Kept:** bytes typed while a program runs, while a command prints or asks, and between the log-in and the
  first `@` are all kept, in order, and read by whatever reads the terminal next (the next `@`, or a command's
  question).
- **Echo:** shown when the bytes are READ, not when typed: every typed-ahead line appeared after the program's
  `E` and the `@`. (Lane 2 can show only the order of output, not the time of each byte.)
- **Limit:** 72 bytes on this terminal. Bytes typed after the 72nd are thrown away, the RETURN among them, with
  no BEL (the only BEL in the console text is in the XROUT start line).
- **Clearing:** ESCAPE (a user break) throws away the bytes typed before it. The end of a program does not.
- Not measured: whether 72 is the same on other terminals (the buffer size is set per terminal at generation:
  not read), and what happens to bytes typed after an ESCAPE while the program is still breaking (the attempt
  in command file TA2 was spoiled: PTAH ended before the keys came).

## 3. sintranx

| Case | sintranx | Same as lane 2? |
|---|---|---|
| (a) one line during PTAH | kept, run at the next `@`, echoed when read | yes |
| (a) during PTARD after it read its byte | kept: `QBE`, `@SET-TERMINAL-TYPE,,6`, `@GET-TERMINAL-TYPE` | yes |
| (d) `SET-TERMINAL-TYPE,,6` + `GET-TERMINAL-TYPE` during PTAH | both run; `TERMINAL TYPE: 6` | yes |
| (b) `SET-TERMINAL-TYPE,,6` sent the moment the terminal is listed after start (`--user SYSTEM`, as tools/snx/chat-typing.py starts it; three runs, with and without `--mon-log`) | kept every time; `GET-TERMINAL-TYPE` then gave 6 | yes |
| (f) ESCAPE after `WHO-IS-ON` RETURN during PTAH | **no break**: `BE`, then WHO-IS-ON ran | **no** |
| (e) 300 `X` and RETURN during PTAH | the line editor showed 79 `X`, then the RETURN ended it | **no** (72, and the RETURN lost) |
| (e) 40 `X` RETURN 40 `Y` RETURN | both whole lines kept | **no** (31 `Y`, no RETURN) |

So the loss of P42 was **not reproduced**: in every case tried sintranx kept the typed-ahead lines. What was
found instead are two differences:

1. **ESCAPE behind typed-ahead bytes does not break the program** (BUGS.md P43). Read in ndmonlib:
   `mon_console_poll_user_break` (`src/support/mon_file_table.c`) looks only at the OLDEST waiting byte
   (`peek_char`); `mon_tin_arrive` stops before an ESCAPE but runs only while the driver has echo control. An
   ESCAPE with other bytes in front of it is never seen until those bytes are read. SINTRAN III tests every byte
   for the break when it comes in (`mon_terminal_input.h`, 017-S3SMPIT), so it broke, and threw the bytes before
   it away.
2. **No 72-byte limit**: sintranx's console keeps 1024 keys (`SX_CONSOLE_KEYS`, `src/app/console.h`) and
   ndmonlib's terminal buffer 4096 (`MON_TERM_INPUT_MAX`, "not measured", ndmonlib BUGS M7). Lane 2 keeps 72.

## 4. A second terminal, and the fix

Lane 2, the telnet terminal of nd100x's terminal server (it calls it "Terminal 39"), user SYSTEM, command file
`TA3.cmds` (run with `ND_WORK_USER=SYSTEM`, `LANE2_TELNET_PORT` and the PTAH built by `lane2-nd100.sh`):

- `PTAH`, then 100 `Z` during the wait: after `BE`, `@` and 72 `Z`; the RETURN typed later ended the line
  (`TOO LONG PARAMETER`). No BEL in the terminal's text. So 72 on this terminal too.
- `PTAH`, `WHO-IS-ON` RETURN, ESCAPE during the wait: `B`, `USER BREAK AT 6B`, `@`; WHO-IS-ON never echoed or run.

Where 72 comes from in SINTRAN III is not read: the input datafield's word 15B MAX (CFREE starts at it,
MP-P2-1.NPL 051702B), set at generation (ND-60.112.01 appendix A). The manual's example output datafield has
120+120; the input one was not found.

The driver's order for each typed byte (MP-P2-TERM-DRIV.NPL TYENT 054633B..055157B, read): capital letters,
the page count and the NUL, `CALL ESCAPE` (054756B) on every byte, CTRL-O, CFREE 0 throws the byte away
(055000B), then the echo and break tests only with echo control (5ECHO, 055026B), else the byte is put in the
buffer untested (ADDCH 055063B). ndmonlib e2a3d8b does the same (BUGS.md P43).

## 5. Files

- Probes: `tools/image/nd100-probes/TAH.MAC`, `TARD.MAC` (built with `lane2-nd100.sh`).
- Command files: `tools/image/lane2-commands/TA1.cmds` (cases a, d, f, c, e with 300, b) and `TA2.cmds`
  (the two 40-character lines, 100 characters), run with `LANE2_FILES=<PTAH.PROG>=LANE2/PTAH:PROG`;
  `TA3.cmds` (the telnet terminal, section 4).
