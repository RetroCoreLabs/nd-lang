# sintranx used as its owner uses it: B2 sweep (2026-12-10)

What was run: the B1 test sintranx (its own build of sintranx master, binary dated 2026-12-10 12:48),
headless (SDL dummy video, software renderer), logged in as SYSTEM. Two ways:

- `src/tests/test_console_sweep.py` from sintranx `a9d7209`, all five parts (programs with 8 jobs,
  commands, everyday, mode, desktop). Each sintranx it starts runs on a private copy of the B1 root
  (`SYSTEM` holds 538 :PROG, 242 :BPUN, 18 :DOM) on a port of its own.
- By hand through the MCP server of the B1 test sintranx itself (started with its `start.sh`, port 5860, on
  its own root): everyday commands, abbreviations, a remote name, a long listing, ESCAPE, two terminals,
  a game. Only commands that change no file were typed there.

Done by an AI session in WSL; no real ND hardware. What SINTRAN III itself shows for each line was not
compared in this round: the rows say what a user of sintranx sees.

## 1. The sweep's commands part runs on its own again

Before: after the first command every row had an empty screen and the run ended in "no such terminal"
(`sintranx-user-sweep-2026-12-09.md` section 7.2). Cause, read in the code and shown step by step:
the MCP `terminal_readscreen` answer ends with a line `cursor row R column C` (sintranx `src/mcp/mcp.c`),
so the sweep's test "does the screen end with @" was never true; the sweep then typed `EXIT` at the @
prompt, which closed the terminal (`run` answered "the terminal closed"), and every later command went to a
terminal that no longer existed. Fixed in sintranx `a9d7209` (the prompt is read on the cursor's row), with
ctest `sintranx_mcp_client`, which failed before the fix.

## 2. Programs (798)

| Result | Programs |
|---|---|
| stopped | 340 |
| still running after 6 s with text on the screen (waits for input) | 207 |
| no output at all, still running after 20 s (hang or silent wait - not told apart) | 131 |
| ended | 114 (67 of them with an error text on the screen) |
| the typed name is a command (an odd file name, or a name a command abbreviation also matches) | 6 |

Of the 340 stops, the largest groups (one program can be in only one):

| Cause | Programs |
|---|---|
| `ERROR 24 ... PRIVILEGED INSTRUCTION` / `ILLEGAL INSTRUCTION` (SINTRAN III's own answer, measured earlier) | 102 |
| a loader refusal (Could not load ..., no start address, a :BPUN that does not start by itself) | 125 |
| 321B function 7 after an earlier stop | 17 |
| a MON call with no ND-100 calling form (13 + 8 for 60B) | 21 |
| 220B DirectOpen on another user's file | 11 |

Stops not in `docs/not-implemented-stops.md` before this round are added there, marked "Seen first in the
B2 sweep": programs rows 26 (four NFS :DOM files end at once on `invalid instruction 0x00` at address 0)
and 27 (257B with a type, user or quotes in the name, XIN0001U-A00); 21 more programs in loader rows L1-L5,
among them **MAC and FTN** (`Could not load Bank 2`) and ASSEMBLER-500 (file shorter than its bank).

Example of a game: `YATZY` on the second terminal shows nothing for 8 s; ESCAPE gives
`USER BREAK AT   33641B` and the @ prompt, and the next command works.

## 3. Commands (252, as ndmonlib `metadata/sintran_commands.txt` lists them)

Each typed as its full name and as an abbreviation (first two letters of each part); 506 rows.

| Result (full name) | Commands |
|---|---|
| `<name>: not in sintranx yet` | 184 |
| `<name>: not done: <why>` | 10 (RT, ABORT, RTOFF, LIST-RT-DESCRIPTION, SET-ERROR-DEVICE, GET-ERROR-DEVICE, DELETE-BATCH-QUEUE-ENTRY, DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT, TAKE-USER-SPACE, all without parameters) |
| answers, or asks its first question | 58 |

Abbreviations: 80 answered `AMBIGUOUS COMMAND` (for example `CO`, `RE`, `CH-PA`), which the sweep does not
count as a fault. `LOGOUT` closed the terminal window. New stop: DELETE-BATCH-QUEUE-ENTRY without its
parameters (row C10).

Remote names: `LIST-FILES D100.(SYSTEM)` asks `OUTPUT FILE:`, then prints
`LIST-FILES: not done: a file name on another system: no COSMOS file-access client in this host (BUGS.md M91)`;
`COPY-FILE "SWEEPR:SYMB",D100.(SYSTEM)X:SYMB` the same for COPY-FILE. (Already listed, row C6 and M91.)

## 4. Everyday use (17 of 17 as the sweep expects) and by hand

| Typed | What the user sees |
|---|---|
| `WHO-IS-ON` | `===>      1  SYSTEM`; with a second terminal open also `36  SYSTEM` (the second window is terminal 36) |
| `li-fi`, RETURN at `FILE NAME:` and `OUTPUT FILE:` | 830 files of SYSTEM, no paging, then @ |
| `LIST-USERS`, two RETURNs | `USER 0 : PACK-ONE:SYSTEM`, `USER 9 : PACK-ONE:GUEST` |
| `DATCL` | ` 13.32.49     10 DECEMBER   1996` (the date shift) |
| `GET-TERMINAL-TYPE`, RETURN | `TERMINAL TYPE:     103` |
| `TIME-USED` | CPU time and time logged on |
| `HELP LIST-FILES`, RETURN at `OUTPUT FILE:` | `LIST-FILES` |
| `li-te`, `DIR-STAT`, `LI-DIR-EN`, `USER-STATISTICS`, `LIST-DEVICE-FUNCTIONS` | `<full name>: not in sintranx yet` |
| `XYZZY-NONSENSE` | `"XYZZY-NONSENSE"` / `NO SUCH FILE NAME` |
| create, copy, rename, delete a file; `LIST-FILES VTP,,`; type-ahead of two lines | as expected (the sweep's checks) |

ESCAPE during `LIST-FILES (SYSTEM),,`: the whole listing (830 files) was printed and the next command
worked, by hand and in the sweep. Whether the ESCAPE reached sintranx before the listing had ended was not
shown, so this round says nothing about whether ESCAPE stops a listing. NOT VALIDATED either way.

## 5. MODE jobs (14 in the root: all 14 with a fault line)

Most fault lines are commands not built (`SINTRAN-SERVICE-PROGRAM`, `STOP-SPOOLING`,
`SET-PERIPHERAL-FILE`, `DEFINE-REENTRANT-PROGRAM`, `UNFIX`: row C1), then `ILLEGAL PARAMETER`,
`ILLEGAL COMMAND` and ` *** BATCH JOB ABORTED ***`. Three new `not done` forms (row C11) come from opens of
files of user COSMOS-BASIC, which the root's user list does not have. XMSGRE:MODE stops at
`200B XMSGFunction: XROUT: XSLKI on unit 001362B, and no network is attached` (sintranx has no link
configured in this root).

## 6. Desktop (16 of 16)

Every start-menu row opens its window, several terminals each answer WHO-IS-ON, the task list names the
terminals, the services list shows SSH and FASERV stopped.

## 7. Words users should not see (ndmonlib and loader texts, not fixed here)

- The 104B stop text shown on screen names `nd-lang probe G104` (PICDISP-02, TF-MAIN-N09).
- Stop texts on screen name `BUGS.md M42`, `M59`, `M91`, `YAML`, `calling.nd100`, `mon_work_151B`,
  `mon_xmsg_set_net`.
- Loader refusals print the host path of the program file (`/tmp/.../root/SYSTEM/AIM.PROG`; on the B1
  sintranx its own root folder).
