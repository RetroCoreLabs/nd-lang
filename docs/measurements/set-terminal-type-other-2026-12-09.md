# SET-TERMINAL-TYPE of another terminal (2026-12-09)

Who and where: an AI session in WSL, for the nd-lang work; no real ND hardware. Lane 2 = SINTRAN III VSX/500 L
on nd100x with its emulated ND-5000, a private copy of `ND5000.IMG` for each run, the SMD pack only, console
only (terminal 1; no telnet line, so nobody is logged in on any other terminal). Run by
`tools/image/lane2-commands.sh` with `tools/image/lane2-commands/STA1.cmds` (`ND_WORK_USER=SYSTEM`) and
`STA2.cmds` (`ND_WORK_USER=LANE2`). Earlier, by SYSTEM: `SET-TERMINAL-TYPE 36,53` and `39,53` printed an empty
line and GET gave 53 (`terminal-numbers-2026-12-02.md` section 7).

## 1. By SYSTEM (STA1)

| Typed | Printed |
|---|---|
| `GET-TERMINAL-TYPE 36` | empty line, `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE 36,53` | empty line |
| `GET-TERMINAL-TYPE 36` | empty line, `TERMINAL TYPE:      53` |
| `SET-TERMINAL-TYPE 39,7`, then `GET-TERMINAL-TYPE 39` | empty line; `TERMINAL TYPE:       7` |
| `SET-TERMINAL-TYPE 5,53`, `2,53`, `999,53`, `0,53` | `ILLEGAL PARAMETER` (no empty line before it) |
| `GET-TERMINAL-TYPE 0` | `ILLEGAL PARAMETER` |
| `SET-TERMINAL-TYPE 880,-1`, then `GET-TERMINAL-TYPE 880` | empty line; `TERMINAL TYPE:  -    1` |
| `SET-TERMINAL-TYPE 36,65536`, then `GET-TERMINAL-TYPE 36` | empty line; `TERMINAL TYPE:       0` |
| `SET-TERMINAL-TYPE 36,X` | `ILLEGAL PARAMETER` |
| `SET-TERMINAL-TYPE 37`, answer `103` | `TERMINAL TYPE: ` asked; then `GET-TERMINAL-TYPE 37` gave 103 |

So SYSTEM sets the type of a terminal nobody is logged in on (36, 37, 39, 880 here), and GET of that terminal
gives it back. 65536 is kept as 0 and -1 as -1, as for the own terminal.

## 2. By LANE2, not SYSTEM (STA2)

| Typed | Printed |
|---|---|
| `SET-TERMINAL-TYPE 36,53` | empty line, `YOU ARE NOT AUTHORIZED TO DO THIS`, empty line |
| `GET-TERMINAL-TYPE 36` | empty line, `TERMINAL TYPE:       0` (not set) |
| `SET-TERMINAL-TYPE 5,53`, `999,53` | `ILLEGAL PARAMETER` |
| `SET-TERMINAL-TYPE 1,53` | empty line (1 is the own terminal there) |

A number that is no terminal is refused before the user is looked at. The question form for LANE2 naming
another terminal (`SET-TERMINAL-TYPE 37`, then the type) was not measured: the line was typed as the answer to
the `TERMINAL NUMBER:` question left open by the line before it.

## 3. Not measured

- A terminal with somebody logged in on it, set by SYSTEM from another terminal (this machine had no second
  line). `terminal-numbers-2026-12-02.md` section 7 measured `39,53` with LANE2 logged in on 39: an empty line, and
  GET gave 53.
- User RT.

## Where it is built

ndmonlib 03f1374 (`src/support/mon_command_line.c`, `run_set_terminal_type` and `run_get_terminal_type`; test
`command_line`, the cases in `test/commands/commands.json`).
