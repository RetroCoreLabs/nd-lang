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

Not built in the builds m19 and m20. It is expected in the build m21 (ndmonlib c59edd4); not run yet.

## Open

- Not measured on real SINTRAN III: an output file other than the terminal; a terminal that is running a program.
