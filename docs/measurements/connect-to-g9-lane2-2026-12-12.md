# CONNECT-TO on lane 2 for sintranx PLAN G9: CT2, CT14, CT15, CT16 (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), one machine, a private copy of the lane-2 pack, SYSTEM
on terminal 1, XMSG system 100 LANE2 (`XMSG-COMMAND`: `DEFINE-LOCAL-SYSTEM 100`, `DEFINE-REMOTE-NAME 100,LANE2,100`),
`START-TADADM`. The program is `(SYSTEM)COS-CONN-TO-E02:PROG`, the file sintranx's tests use (its
`src/local.mk` SX_COS_CONN_TO_PROG), put on the pack with ndtool. Script `tools/image/lane2-cosmos-user.sh g9`.
Run by an AI session. Raw console bytes from OUT-DIR/session.log; item ids from sintranx `src/docs/cosmos-coverage.md`.

The script's order went off twice (a typed line landed at another prompt than planned); every row below says what
was at the prompt when the line was typed.

## CT2 - by system number, and with no name

| Typed | Raw output |
|---|---|
| `COS-CONN-TO-E02 100` at `@` | `\r\nCOSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987\r\n\r\nUNSUCCESSFUL CONNECT:\r\nUnknown remote system name 100\r\nC-T: ` - the number is taken as a name; the program stays at `C-T: ` |
| `CONNECT-TO` at `C-T: ` | `\r\nSYSTEM NAME: ` (the line end after the typed command, then the question) |
| an empty answer | `\r\n\r\n=== CONNECTION ESTABLISHED ===\r\n    (REMOTE AND LOCAL SYSTEMS ARE THE SAME)\r\n    TAD LOGICAL UNIT NO: 768\r\n    LOCAL CHARACTER IS : 0 (ascii value)\r\n    (Allowed idle time: 1 minute) ` - **no name connects to the own system** |
| (then `CONNECT-TO 100` and RETURN typed into the connection, not logged in, nothing else for a minute) | `\r\n\r\n-- CONNECTION TIMEOUT --` / `To ensure that the TADs are available to active users, ` / `a TAD not logged in cannot be held for more than 1 minute.` / empty / empty / `-- DISCONNECTED FROM: LANE2 -- ` / `Returning to: LANE2 , as user: SYSTEM`; the typed line then reached the local `@`: `"CONNECT-TO"`, `NO SUCH FILE NAME` |

Also seen: `COS-CONN-TO-E02` typed at `C-T: ` gives an empty line and `Illegal command`, then `C-T: `.

## CT14 - SERVICE-PROGRAM and CHANGE-LOCAL-CHARACTER

```
C-T: SERVICE-PROGRAM\r\n
\r\n
CONNECT-TO service-program - Version E02.\r\n
CT-SERV: HELP\r\n
COMMAND: CHANGE-LOCAL-CHARACTER\r\n
\r\n
          CHANGE-LOCAL-CHARACTER  <ASCII VALUE: >\r\n
CT-SERV: 
```

- The service program's prompt is `CT-SERV: `. `HELP` asks `COMMAND: `; the answer `CHANGE-LOCAL-CHARACTER` printed
  that command's line (10 spaces, the name, two spaces, `<ASCII VALUE: >`). HELP with an empty answer was not tried.
- At `CT-SERV: `: `1`, `LIST-LOCAL-CHARACTER` and `SCRIPT` each gave `\r\n\r\nIllegal command\r\n` and the prompt;
  an empty line gave `\r\n\r\nCT-SERV: `.
- `CHANGE-LOCAL-CHARACTER 0` at `CT-SERV: `: `\r\n\r\nCT-SERV: ` (no message).
- `EXIT` at `CT-SERV: `: `\r\n\r\nC-T: ` - back to CONNECT-TO's prompt.
- `LIST-LOCAL-CHARACTER` at `C-T: `: `OCTAL VALUE OF LOCAL CHARACTER: 0`.
- Not measured: CHANGE-LOCAL-CHARACTER with no parameter (its question) and with a value other than 0, and the
  local character after such a change.

## CT15 - SCRIPT

`SCRIPT` at `CT-SERV: ` is `Illegal command` (above). SCRIPT typed at `C-T: ` was not tried; the C-T: HELP list
(`cosmos-user-commands-lane2-2026-12-09.md`, CT9) does not name it.

## CT16 - a second CONNECT-TO inside a connection

`COS-CONN-TO-E02 LANE2` (TAD unit 769), ESCAPE, SYSTEM logged in through the TAD (`(Allowed idle time: 30 minutes) `
and the remote prompt `R@`), then `COS-CONN-TO-E02 LANE2` there:

```
R@COS-CONN-TO-E02 LANE2\r\n
\r\n
TERMINAL ACCESS DENIED:\r\n
You are already remotely connected. Please return to\r\n
your local system and disconnect before new connection.\r\n
R@
```

Then the local character (0) twice: `\r\n-- DISCONNECTED FROM: LANE2 -- \r\nReturning to: LANE2 , as user: SYSTEM`.

CT16 from a batch job: **not measured** - the batch commands were typed after the run had logged SYSTEM out, so
they reached no `@`. CT18 (a malfunction): not provoked in this run.
