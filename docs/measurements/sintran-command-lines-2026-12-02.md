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
| TIME-USED | - | Two lines |
| WHO-IS-ON X, WHO-IS-ON , | - | The parameter is passed over |
| MODE | `INPUT FILE: `, `OUTPUT FILE: ` | Lines need `@`, spaces before and after it are allowed, blank lines too. A line without `@`: empty line, ILLEGAL COMMAND, ` *** BATCH JOB ABORTED ***`. A nested MODE works; a program reads the next lines; questions in a CR LF file read odd answers |

Another user's file renamed, deleted or created by SYSTEM: NOT DIRECTORY ACCESS.

## 3. Not built in ndmonlib

MODE (nd500x keeps its own), TIME-USED, an output file that is there or made new, a user with no name, `;2`.
ndmonlib BUGS.md M57 has the list of the cases that stop by name.
