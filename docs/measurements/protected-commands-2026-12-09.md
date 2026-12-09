# Commands for RT and SYSTEM only, typed by other users, on lane 2 (2026-12-09)

What SINTRAN III VSX/500 L on nd100x (lane 2, a private copy of the pack, the emulated ND-5000) answered on the
console (terminal 1) as LANE2 (an ordinary user the run adds) and as RT. Command file
`tools/image/lane2-commands/PRC1.cmds`, run by `tools/image/lane2-commands.sh` (no real ND hardware).
"Empty line" is CR LF after the echoed line; every answer ends at the `@` prompt.

| Typed | LANE2 | RT |
|---|---|---|
| `RT XYZ` | empty line, `PROTECTED COMMAND`, empty line | empty line, `ILLEGAL PARAMETER`, empty line (no RT program XYZ) |
| `LIST-RT-PROGRAMS` | empty line, `PROTECTED COMMAND`, empty line | - |
| `LIST-RT-ACCOUNT` | empty line, `PROTECTED COMMAND`, empty line | - |
| `LIST-INITIAL-COMMANDS` | empty line, `PROTECTED COMMAND`, empty line | the same |
| `GET-ERROR-DEVICE` | empty line, `PROTECTED COMMAND`, empty line | the same |
| `LIST-SERVERS` | empty line, `PROTECTED COMMAND`, empty line | the same |
| `LIST-RT-DESCRIPTION XYZ` | empty line, `ILLEGAL PARAMETER`, empty line (the command is open to all users) | - |

ndmonlib test `command_line` command_class checks the same answers (GET-ERROR-DEVICE as RT is not among its
cases), and `commands.json` holds the LANE2 ones as cases.
