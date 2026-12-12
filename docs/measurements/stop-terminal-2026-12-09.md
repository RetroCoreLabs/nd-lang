# STOP-TERMINAL on lane 2 (2026-12-09)

What SINTRAN III VSX/500 L on nd100x (lane 2, a private copy of the pack, the emulated ND-5000) answered to
`STOP-TERMINAL` typed on the console (terminal 1) as LANE2 (an ordinary user the run adds), as RT and as SYSTEM.
No telnet terminal was connected, so no other terminal had a user on it. Command file
`tools/image/lane2-commands/STT1.cmds`, run by `tools/image/lane2-commands.sh` (no real ND hardware).

The refusal for a terminal with a user on it is in [log-in-out-2026-12-02.md](log-in-out-2026-12-02.md) section 5:
LANE3 and RT typing `STOP-TERMINAL 39` with LANE2 logged in on 39 got an empty line,
`YOU ARE NOT AUTHORIZED TO DO THIS` and an empty line; SYSTEM stopping a logged-in terminal logs that user out.

## 1. The answers

"Empty line" is CR LF after the echoed line. Every line below ends at the `@` prompt.

| Typed | LANE2 | RT | SYSTEM |
|---|---|---|---|
| `STOP-TERMINAL`, then `39` (LANE2) or `36` (SYSTEM) to `TERMINAL NUMBER: ` | the question, the answer, an empty line | - | the same |
| `STOP-TERMINAL 36` (nobody on 36) | empty line | empty line | empty line |
| `STOP-TERMINAL 39` (nobody on 39) | empty line | empty line | empty line |
| `STOP-TERMINAL 1` (its own terminal) | empty line; still logged in | empty line; still logged in | not typed (log-in-out section 5: the `...WAIT` and ESCOFF question) |
| `STOP-TERMINAL 5` | empty line, `NO TERMINAL` | the same | the same |
| `STOP-TERMINAL 4000` | empty line, `NO TERMINAL` | - | the same |
| `STOP-TERMINAL ,` | empty line, `NO TERMINAL` | - | - |
| `STOP-TERMINAL X` | empty line, `ILLEGAL PARAMETER`, empty line | the same | the same |

So a user other than SYSTEM is refused only when there is somebody to stop: on a terminal nobody uses, and on
its own terminal, the command answers an empty line and does nothing.

## 2. Against the manual

ND-60.128.5 STOP-TERMINAL rule 1: "Permitted only for users RT and SYSTEM." RT was refused like any other user
for a terminal with a user on it (log-in-out section 5). For a terminal nobody uses, every user, LANE2 too, got
an empty line and no refusal. The manual does not name the question `TERMINAL NUMBER: ` nor the text
`NO TERMINAL`.

## 3. Built

ndmonlib 5289384 (`src/support/mon_command_line.c` run_stop_terminal; test `command_line` stop_terminal; cases in
`test/commands/commands.json`). Not built and stopped by name ([not-implemented-stops.md](https://github.com/RetroCoreLabs/sintranx/blob/master/src/docs/not-implemented-stops.md)
row C7): SYSTEM stopping a terminal with a user on it, SYSTEM on its own terminal; not measured and stopped by
name: a terminal at `ENTER`, a negative number, an empty answer to the question.
