# TERMINAL-STATUS - list who is on which terminal (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack, as SYSTEM, two terminals
logged in: logical numbers 1 and 670), boot 185, transcript kept by the MON lane. The manual test is test 129.

**What it does:** prints a heading and one line per logged-in terminal: logical number, user, mode, CPU minutes,
OUT OF, and the last command.

## Questions and answers on real SINTRAN III

| Typed | Real SINTRAN III printed |
|---|---|
| `TERMINAL-STATUS` | `TERMINAL NUMBER:`; RETURN; `INTERVAL(SEC.):`; RETURN; an empty line, the heading ` LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND`, `      1 SYSTEM           COMMAND      0     1  `, `    670 SYSTEM           COMMAND      0     2  `, an empty line, `@` |
| `TERMINAL-STATUS 1,` | the heading and only terminal 1, LAST COMMAND `TERMINAL-STATUS 1,` |
| `TERMINAL-STATUS 670,` | the heading and only terminal 670 |
| `TERMINAL-STATUS 46,` (nobody on it) | the heading only |
| `TERMINAL-STATUS ,` | the heading and both terminals |
| `TERMINAL-STATUS X,` | an empty line, `ILLEGAL PARAMETER`, an empty line, `@` |
| `TERMINAL-STATUS ,5`, ESCAPE after 12 s | the list again every 5 seconds (three lists in 12 seconds), then `@` |

## In sintranx

Build m23, as SYSTEM, the steps of manual test 129 (logged in: terminals 36, 37 and 670; typed on 37). The bytes
were compared with real boot 185:

- With no parameters: `TERMINAL NUMBER:`, `INTERVAL(SEC.):`, an empty line, the heading, one line per terminal, an
  empty line, `@`. The same form, byte for byte in the layout.
- `TERMINAL-STATUS 46,`: the heading only. The same.
- `TERMINAL-STATUS ,`: all terminals; terminal 37's LAST COMMAND is `TERMINAL-STATUS ,`. The same.
- `TERMINAL-STATUS X,`: an empty line, `ILLEGAL PARAMETER`, an empty line, `@`. The same, byte for byte.
- The OUT OF column: m23 showed 0 for every terminal, read within a minute of log-in. On m24 (md5
  d79212d75e6279ec9f38460a4e2f3e46) it is 0 three seconds after log-in and 2 after 156 seconds, the minutes since
  log-in. The same as real, which showed 1 and 2 for terminals logged in at different times.

## Open

- Not measured on real SINTRAN III: an output file other than the terminal; a terminal that is running a program.
