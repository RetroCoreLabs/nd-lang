# Ranked commands at the @ prompt, first look (lane 2, 2026-12-13)

Machine: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (lane 2), a private copy of the pack.
`tools/image/lane2-commands.sh` with `tools/image/lane2-commands/RNK1.cmds`, as user LANE2 (class 0).

| Typed | Printed |
|---|---|
| `TERMINAL-STATUS 1,0` | ` LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND`, then `      1 LANE2            COMMAND      0     0  TERMINAL-STATUS 1,0` |
| `TERMINAL-STATUS 0,0` | ILLEGAL PARAMETER |
| `TERMINAL-STATUS 777,0` | the heading line only |
| `TERMINAL-STATUS` | `TERMINAL NUMBER: ` (left with ESCAPE) |
| `PRLS 1,0`, `PRLS 77,0`, `PRLS` | PROTECTED COMMAND (no question asked) |
| `SET-LOCAL-MODE` | nothing, back at @ |
| `ENABLE-TERMINATION-HANDLING` | `RT OR BACKGROUND? ` (left with ESCAPE) |
| `RELEASE-DIRECTORY NOSUCH-DIR` | DIRECTORY NOT ENTERED |

Built from this in ndmonlib: RELEASE-DIRECTORY of a name that is not an entered directory (026B). PRLS for a
user below its class was already refused by the class check of the command table. The rest needs more runs:
what TERMINAL-STATUS prints in each column for a busy terminal, what SET-LOCAL-MODE changes, and the answers
after `RT OR BACKGROUND?`.
