# SINTRAN III commands: where real SINTRAN III and the manual differ

The help in sintranx (EXPLAIN, DESCRIBE, the help window and the MCP help tools) shows only the manual's
text: the SINTRAN III Reference Manual ND-60.128.5 EN, the page of each command, whole and in its own
order. This page lists what the help does not show: where real SINTRAN III does something other than the
manual says, where the manual's text is unclear or wrong, and which commands are in one list but not the
other.

"Real SINTRAN III" here is SINTRAN III VSX/500 L running on the nd100x emulator with an emulated ND-5000,
from a disk pack of a real machine. No real ND hardware was used. Each row names the manual page and the
measurement page in `docs/measurements/` that shows it.

The manual text used is the OCR copy in NDInsight (`Reference-Manuals/ND-60.128.5 EN SINTRAN III Reference
Manual.md`). Each row of (b) was checked against the scanned pages of the printed manual that copy was made from
(the PDF of ND-60.128.5 EN; NDInsight holds only the text). The page numbers below are the PDF's page numbers, as
ndmonlib `test/commands/commands.json` gives them; the printed page number is 6 lower.

Every row of (a) is a note that the manual is wrong: sintranx does what real SINTRAN III does, and the row says
how that was checked (ndmonlib test `sintran_commands` and sintranx test `commands_console` both type the cases of
`commands.json`; the console test skips cases typed as another user than LANE2).

## (a) Real SINTRAN III does something other than the manual says

| Command | Manual (page) | Real SINTRAN III | Measurement | sintranx |
|---|---|---|---|---|
| CREATE-FRIEND | Rule 3 (page 66): a new friend gets read, write and append (RWA). | After a start of the system, with no SET-INITIAL-FRIEND-ACCESS given, every new friend got READ only. | `friends-2026-12-09.md` section 2 and section 8 (command file FRA1) | matches real SINTRAN III: `commands.json` CREATE-FRIEND cases (`CREATE-FRIEND RT`, then `LIST-FRIENDS RT,,` gives `READ`), ndmonlib 5289384; passed in `sintran_commands` and `commands_console` |
| SET-FRIEND-ACCESS | `<access type>` (page 260): "default = no change". | An empty answer set the access to NONE. | `friends-2026-12-09.md` section 5 and section 8 (FRA1) | matches real SINTRAN III: `commands.json` SET-FRIEND-ACCESS cases (`SET-FRIEND-ACCESS SYSTEM,` with an empty answer, then `NONE`), ndmonlib 5289384; passed in both tests |
| SET-INITIAL-FRIEND-ACCESS | `<access>` (page 262): "default = no change". | An empty answer set the access to NONE. | `friends-2026-12-09.md` section 6 and section 8 (FRA2, as SYSTEM) | matches real SINTRAN III: `commands.json` SET-INITIAL-FRIEND-ACCESS cases (as SYSTEM: an empty answer, then a new friend gets `NONE`), ndmonlib 5289384; passed in `sintran_commands` (typed as SYSTEM, so the console test skips them); also ndmonlib test `command_line` friends |
| STOP-TERMINAL | Rule 1 (page 294): permitted for users RT and SYSTEM. | User RT got `YOU ARE NOT AUTHORIZED TO DO THIS` for another terminal with a user on it, like any user but SYSTEM; for its own terminal the command did nothing. For a terminal nobody uses, every user (LANE2 too) got an empty line and no refusal. Only SYSTEM could stop a terminal. | `log-in-out-2026-12-02.md` section 5; `stop-terminal-2026-12-09.md` (STT1, as LANE2, RT and SYSTEM) | matches real SINTRAN III for these answers: ndmonlib 5289384 (built from the measurement; test `command_line` stop_terminal failed 26 checks before it, 0 after; `commands.json` STOP-TERMINAL cases). SYSTEM stopping a terminal with a user on it is not built and stops by name ([not-implemented-stops.md](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md) row C7) |

### What real SINTRAN III shows that the manual does not describe

The manual names the parameters but not the questions SINTRAN asks for a missing one, nor the messages
it gives. These do not go against the manual; they add to it.

sintranx: every row below matches real SINTRAN III. Each has cases in `commands.json` that pass in ndmonlib test
`sintran_commands` and in sintranx test `commands_console` (run on sintranx 9b8020f with ndmonlib's tree of
2026-12-09: 62 passed, 0 failed; the cases typed as SYSTEM or RT run only in `sintran_commands`).

| Command | Manual page | Real SINTRAN III | Measurement |
|---|---|---|---|
| MODE | 200 | asks `INPUT FILE: ` and `OUTPUT FILE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| HELP | 156 | asks `COMMAND: ` and `OUTPUT FILE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| SET-TERMINAL-TYPE | 273 | asks `TERMINAL NUMBER: ` and `TERMINAL TYPE: `; `ILLEGAL PARAMETER` for a number that is no terminal; `YOU ARE NOT AUTHORIZED TO DO THIS` for another terminal by a user other than SYSTEM (as rule 1 says) | `sintran-command-lines-2026-12-02.md` section 2, `set-terminal-type-forms-2026-12-09.md` section 3, `set-terminal-type-other-2026-12-09.md` |
| GET-TERMINAL-TYPE | 151 | asks `TERMINAL NUMBER: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| STOP-TERMINAL | 294 | asks `TERMINAL NUMBER: `; `NO TERMINAL` for a number that is no terminal (5, 4000) and for the empty field; `ILLEGAL PARAMETER` for a word | `log-in-out-2026-12-02.md` section 5, `stop-terminal-2026-12-09.md` |
| CREATE-USER | 68 | asks `USER NAME: `; another user than SYSTEM gets `YOU ARE NOT AUTHORIZED TO DO THIS` (as rule 1 says for a hard disk) | `sintran-command-lines-2026-12-02.md` section 2 |
| LIST-USERS | 190 | asks `USER NAME: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| CREATE-FILE | 65 | asks `FILE NAME: ` and `NUMBER OF PAGES: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| DELETE-FILE | 83 | an empty name gives `NO SUCH FILE NAME` | `sintran-command-lines-2026-12-02.md` section 2 |
| RENAME-FILE | 224 | asks `FILE NAME: ` and `NEW FILE NAME AND TYPE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| CREATE-FRIEND, DELETE-FRIEND, SET-FRIEND-ACCESS | 66, 84, 260 | `NO SUCH USER NAME IN MAIN DIRECTORY` (CREATE-FRIEND) and `NO SUCH USER NAME` (the other two) for a name that is no user | `friends-2026-12-09.md` sections 2, 3 and 8 |
| RT, LIST-RT-PROGRAMS, LIST-RT-ACCOUNT, LIST-INITIAL-COMMANDS, GET-ERROR-DEVICE | 235, 183, 179, 174, 149 | an ordinary user gets `PROTECTED COMMAND` (as the rules say: RT and SYSTEM, or SYSTEM, only) | `protected-commands-2026-12-09.md` (PRC1, as LANE2 and RT) |

## (b) The manual's text is unclear or wrong

| Command | Manual (page) | What is wrong or unclear |
|---|---|---|
| HELP | page 156 (printed 150) | The format reads `@LIST-DEVICE-FUNCTIONS <command>,<output file>` under the heading HELP; the parameters and the example (`@HELP EX,`) are HELP's. The printed page says the same: a fault of the manual, not of the OCR copy. |
| SET-FRIEND-ACCESS | page 260 (printed 254) | `<access type>`: "see see @SET-FILE-ACCESS, rule 2" (the word twice). The printed page says the same. |
| SET-FRIEND-ACCESS, SET-INITIAL-FRIEND-ACCESS | pages 260, 262 | "default = no change" for the access; real SINTRAN III sets NONE (see (a)). |
| STATUS | page 285 | Rule 2 ("The printout is as follows:") is followed by a table of registers; the help now shows it. Listed because an earlier copy of the help lost it. |

Faults of the OCR copy, corrected there and in `commands.json` (so the help shows the printed text):

| Command | Page | OCR copy | Printed page |
|---|---|---|---|
| WFILE | page 309 (printed 303) | `Related SINTRAN III commands: RFILК`, the last letter a Cyrillic К | `RFILE` (ndmonlib 5289384) |
| CLADJ | page 47 (printed 41) | `see ØSET`, `started by ØABSET` | `see @SET`, `started by @ABSET` (ndmonlib a15a700) |
| INITIAL-COMMAND | page 160 (printed 154) | `written on one line without Ø.` | `without @.` (ndmonlib a15a700) |
| CHANGE-DIRECTORY-ENTRY | page 42 (printed 36) | `from 33ₐ to 20ₐ` | `from 33₈ to 20₈`, octal (ndmonlib a15a700) |
| SET-BLOCK-SIZE | page 253 (printed 247) | `WFÍLE` | `WFILE` (ndmonlib a15a700) |
| MAIN-FORMAT (ND-500 Monitor) | page 487 (printed 481) | `ØDUMP`, three times | `@DUMP` (not in `commands.json`) |

`tools/gen_command_tests.py` run on the corrected NDInsight text gives the same `commands.json`. Every other
character outside plain ASCII in the manual text of `commands.json` was looked at: the subscripts `₈`, `₁` and `₀` are the
number bases the printed pages print (WFILE: `1000₁₀`, `101₈`), and the quotes in `<‘F’ or ‘R’>` stand for the printed
straight quotes; they were left. No `?` stands inside a word there. Not corrected: places where the OCR turned a
subscript into a digit (CHANGE-DIRECTORY-ENTRY rule 8 `0 - 178` for `0 - 17₈`, and more in the manual); they
were not swept.

## (c) Commands in one list but not the other

`HELP,,,` on real SINTRAN III lists 252 commands (ndmonlib `metadata/sintran_commands.txt`). These nine
have no page in ND-60.128.5 (the name is nowhere in its text):

AUTOMATIC-ND5000-ERROR-MESSAGES, FILE-SYSTEM-ERROR-MESSAGES, LIST-ALL-OPEN-FILES, LIST-SERVERS,
SET-DIRECTORY-AVAILABLE, SET-DIRECTORY-UNAVAILABLE, SET-MASS-STORAGE-SIZE, START-SERVERS, UNLOCK-DIRECTORY.

The help shows for each: "The manual ND-60.128.5 has no page for <name>."

The other way, these two have a page in the manual (page headings `@CHANGE-BACKGROUND-SEGMENT-SIZE` and
`@INITIALIZE-ERROR-LOG`) but `HELP,,,` on real SINTRAN III does not list them:

CHANGE-BACKGROUND-SEGMENT-SIZE, INITIALIZE-ERROR-LOG.

## How this list was made

- (a) and (b): every measured question, refusal and difference in ndmonlib `test/commands/commands.json`,
  set against the manual text in the same file; and the measurement pages in `docs/measurements/` that
  compare a command with ND-60.128.5 (searched for "manual"; each row above was read in full).
- (c): the names of `HELP,,,` against the page headings of the manual, then each missing name searched in
  the whole manual text.
- Not yet compared: commands that were never measured on real SINTRAN III (most of the 252). A row is
  added here when a measurement finds a difference.
