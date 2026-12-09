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
Manual.md`). Where a fault may be in that copy and not in the printed manual, the row says so.

## (a) Real SINTRAN III does something other than the manual says

| Command | Manual (page) | Real SINTRAN III | Measurement |
|---|---|---|---|
| CREATE-FRIEND | Rule 3 (page 66): a new friend gets read, write and append (RWA). | After a start of the system, with no SET-INITIAL-FRIEND-ACCESS given, every new friend got READ only. | `friends-2026-12-09.md` section 2 and section 8 |
| SET-FRIEND-ACCESS | `<access type>` (page 260): "default = no change". | An empty answer set the access to NONE. | `friends-2026-12-09.md` section 8 |
| SET-INITIAL-FRIEND-ACCESS | `<access>` (page 262): "default = no change". | An empty answer set the access to NONE. | `friends-2026-12-09.md` section 8 |
| STOP-TERMINAL | Rule 1 (page 294): permitted for users RT and SYSTEM. | User RT got `YOU ARE NOT AUTHORIZED TO DO THIS` for another terminal; for its own terminal the command did nothing. Only SYSTEM could stop a terminal. | `log-in-out-2026-12-02.md` section 5 |

### What real SINTRAN III shows that the manual does not describe

The manual names the parameters but not the questions SINTRAN asks for a missing one, nor the messages
it gives. These do not go against the manual; they add to it.

| Command | Manual page | Real SINTRAN III | Measurement |
|---|---|---|---|
| MODE | 200 | asks `INPUT FILE: ` and `OUTPUT FILE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| HELP | 156 | asks `COMMAND: ` and `OUTPUT FILE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| SET-TERMINAL-TYPE | 273 | asks `TERMINAL NUMBER: ` and `TERMINAL TYPE: `; `ILLEGAL PARAMETER` for a number that is no terminal; `YOU ARE NOT AUTHORIZED TO DO THIS` for another terminal by a user other than SYSTEM (as rule 1 says) | `sintran-command-lines-2026-12-02.md` section 2, `set-terminal-type-forms-2026-12-09.md` section 3, `set-terminal-type-other-2026-12-09.md` |
| GET-TERMINAL-TYPE | 151 | asks `TERMINAL NUMBER: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| STOP-TERMINAL | 294 | asks `TERMINAL NUMBER: `; `NO TERMINAL` for a number that is no terminal | `log-in-out-2026-12-02.md` section 5 |
| CREATE-USER | 68 | asks `USER NAME: `; another user than SYSTEM gets `YOU ARE NOT AUTHORIZED TO DO THIS` (as rule 1 says for a hard disk) | `sintran-command-lines-2026-12-02.md` section 2 |
| LIST-USERS | 190 | asks `USER NAME: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| CREATE-FILE | 65 | asks `FILE NAME: ` and `NUMBER OF PAGES: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| DELETE-FILE | 83 | an empty name gives `NO SUCH FILE NAME` | `sintran-command-lines-2026-12-02.md` section 2 |
| RENAME-FILE | 224 | asks `FILE NAME: ` and `NEW FILE NAME AND TYPE: ` | `sintran-command-lines-2026-12-02.md` section 2 |
| CREATE-FRIEND, DELETE-FRIEND, SET-FRIEND-ACCESS | 66, 84, 260 | `NO SUCH USER NAME IN MAIN DIRECTORY` (CREATE-FRIEND) and `NO SUCH USER NAME` (the other two) for a name that is no user | `friends-2026-12-09.md` sections 2, 3 and 8 |
| RT, LIST-RT-PROGRAMS, LIST-RT-ACCOUNT, LIST-INITIAL-COMMANDS, GET-ERROR-DEVICE | 235, 183, 179, 174, 149 | an ordinary user gets `PROTECTED COMMAND` (as the rules say: RT and SYSTEM, or SYSTEM, only) | ndmonlib `test/unit/test_command_line.c` command_class, from the recorded real sessions |

## (b) The manual's text is unclear or wrong

| Command | Manual (page) | What is wrong or unclear |
|---|---|---|
| HELP | page 156 | The format reads `@LIST-DEVICE-FUNCTIONS <command>,<output file>` under the heading HELP; the parameters and the example (`@HELP EX,`) are HELP's. Not checked against the printed page: it may be a fault of the OCR copy. |
| SET-FRIEND-ACCESS | page 260 | `<access type>`: "See see @SET-FILE-ACCESS" (the word twice). |
| SET-FRIEND-ACCESS, SET-INITIAL-FRIEND-ACCESS | pages 260, 262 | "default = no change" for the access; real SINTRAN III sets NONE (see (a)). |
| STATUS | page 285 | Rule 2 ("The printout is as follows:") is followed by a table of registers; the help now shows it. Listed because an earlier copy of the help lost it. |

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
