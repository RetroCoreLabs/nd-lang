# MONED's keys inside a program's device-0 read, and the CR LF before @ after a program, on lane 2 (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), a private copy of the base pack (`ND5000.IMG`, only
read), logged in as SYSTEM on terminal 1, with `ND100X_GUEST_MON_TRACE=1`, by an AI session in WSL; no real ND
hardware. The program is COS-CONN-TO-E02 (put on the pack copy with ndtool), whose `C-T:` prompt reads each
line with 1B on device 0, which SINTRAN III reads with MONED (`cosmos-ct-echo-xfm2p-lane2-2026-12-09.md`
section 6). The script was a scratch copy of `tools/image/lane2-cosmos-user.sh` (the same machine, log-in and
XMSG set-up: SET-AVAILABLE, XMSG-COMMAND DEFINE-LOCAL-SYSTEM 100 and DEFINE-REMOTE-NAME 100,LANE2,100,
START-TADADM), then the keys below, each followed by a wait for the next `C-T:`. Two runs: the first sent the
BELL keys together with ESC, which ended the program, so its later keys ran at `@`; the second (the table)
sent ESC last.

sintranx: master, built with `make NDMONLIB=<ndmonlib working tree> BUILD_DIR=...` (the editor moved to
ndmonlib, below), a copy of the test root, `--mon-log`, MCP port 5921, no window; the same keys sent through
the MCP `terminal_send` tool, the bytes read with `terminal_output`.

## 1. The CR LF before @ after a program ends

MON trace after `EXIT` at `C-T:` (the program's last calls, then SINTRAN III's command processor, B=144200B):

```
[GMON 0B]   P=134714   the program's MON 0B (no return)
[GMON 122B] P=047227 ; [GMON 122B] P=047231 ; [GMON 123B] P=047267 ; [GMON 43B] P=050217 ; [GMON 200B] P=050222
[GMON 2B]   P=027011 A=000215      CRLF 026750 through TCO 027010
[GMON 2B]   P=027011 A=000012
[GMON 2B]   P=027011 A=000300      the @ (with its parity bit)
[GMON 4B]   P=026106 ; [GMON 3B] P=026107 ; [GMON 1B] P=027064      EDIT starts reading the next line
```

The program writes nothing after reading `EXIT`; MONED's CR LF ends the `EXIT` line, then SINTRAN III writes
CR LF and `@`, with no CR before the `@`. On the screen: `C-T: EXIT\r\n\r\n@`.

sintranx wrote `C-T: EXIT\r\n\r@`: nothing after the program's end, and its prompt always began with a CR.
Fixed in sintranx `src/shell/shell.c` (CR LF after a program that ended; the CR before `@` only when the
cursor is not at the start of the line). Test `run_nd100_program` (sintranx `src/tests/test_run.c`): the
bytes `@okprog:bpun\r\nOK\r\n@`; before the fix `\r@okprog:bpun\r\nOK\r\n\r@`.

## 2. MONED and the @ prompt are one editor with one old line

MONED (026056B) is `SAT 1` and a jump into EDIT (026060B), the @ prompt's line editor (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/S3CP-PARSER/EDIT.md` section 1). Both
edit against the same old line: in the first run, CTRL-D as the first key at the first `C-T:` copied
`COS-CONN-TO-E02`, the @ line that started the program, and the program answered `Illegal command`.

So the port of EDIT that sintranx had for its @ prompt moved to ndmonlib (`src/support/mon_line_edit.c`, with
the owner's permission, from GPL-2 to MIT), and both ndmonlib's MONED (`mon_1B_InByte.c`) and sintranx's @
prompt (`src/shell/line_editor.c`, the PC keys on top) use it on the session's one editor
(`MonSession.line_edit`).

## 3. The keys (second run)

Each row: the keys typed at `C-T:` (after `LIST-LOCAL-CHARACTER` RETURN, so the old line is
`LIST-LOCAL-CHARACTER`), what lane 2 printed from after `C-T: ` up to the program's answer, and that answer. Octal key
codes. Every row is byte-equal in sintranx, from the program's start up to the long line (1687 bytes).

| Keys | Lane 2 printed | The program answered |
|---|---|---|
| 007 016 034 035 036 037, RETURN | seven BEL, CR LF | nothing, the next `C-T:` |
| TAB, X, RETURN | seven spaces, X, CR LF | Ambiguous command |
| A B, CTRL-L | AB, CR LF | Illegal command |
| CTRL-O `-`, CTRL-O `Q`, RETURN | `LIST`, BEL, CR LF | Ambiguous command |
| CTRL-P `-`, CTRL-P `Q`, RETURN | `%%%%`, BEL, CR LF | nothing |
| A B, CTRL-Q, then C D RETURN | `AB_` CR LF, `CD` CR LF | Illegal command |
| A B, CTRL-K, C D, RETURN | the same as CTRL-Q | Illegal command |
| L I, CTRL-R, RETURN | `LI`, LF, `ST-LOCAL-CHARACTER`, CR LF, `LI`, CR LF | Ambiguous command |
| L I, CTRL-T, RETURN | `LI`, CR LF, two spaces, `ST-LOCAL-CHARACTER`, CR LF, `LI`, CR LF | Ambiguous command |
| CTRL-U, RETURN | `LIST-LO`, CR LF | the LIST-LOCAL-CHARACTER answer |
| A, CTRL-V 001, CTRL-V B, RETURN | `A&AB`, CR LF | Illegal command |
| A B space C D, CTRL-W, RETURN | `AB CD\`, CR LF | Illegal command |
| CTRL-X `-`, CTRL-X `Q`, RETURN | `%%%%%`, BEL, CR LF | nothing |
| CTRL-Y, X Y, RETURN | CR LF, `XY`, CR LF | Illegal command |
| CTRL-Z `-`, CTRL-Z `Q`, RETURN | `LIST-`, BEL, CR LF | Ambiguous command |
| CTRL-S, CTRL-S, RETURN | `%%`, CR LF | nothing |

Earlier rows (first run, same results in sintranx): CTRL-D first copies the @ line; CTRL-C three times
`LIS`; `AB` CTRL-A `X` and `AB` DEL `X` print `AB^X`; CTRL-B CTRL-B CTRL-H `%%ST-LOCAL-CHARACTER`; CTRL-E
`XY` CTRL-E CTRL-F printed `<XY>`, CR LF, and the program answered `Illegal command`.

## 4. Not built: a line over 104 characters, and ESCAPE while MONED reads

- 110 characters and RETURN: lane 2 echoed all 110, then printed `\r\nTOO LONG STRING\r\n\r\n` and the program
  answered `Illegal command`. Where the text comes from (EDIT's message through B-35, EDIT.md section 4) and what
  the program was given are not read. In ndmonlib a 104th character still stops by name.
- In sintranx the same line, sent at once, kept only its first 72 bytes and lost the RETURN: the 72-byte
  type-ahead buffer (ndmonlib e2a3d8b) fills before the program's 1B empties it, while on lane 2 MONED empties
  it as the bytes come. The type-ahead difference is BUGS.md P44.
- `AB` then ESCAPE at `C-T:`: lane 2 printed `AB`, CR LF, `@`: the program ended and the @ prompt came. In
  ndmonlib this still stops by name (`not-implemented-stops.md` row 24).
