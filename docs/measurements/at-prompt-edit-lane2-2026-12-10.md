# The @ prompt's line editor on lane 2: the 105th byte, the display form, lower case, the echo after CTRL-O, -P, -V, -X, -Z (2026-12-10)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), a private copy of the base pack (`ND5000.IMG`, only
read), two boots with `tools/image/lane2-lib.sh` (`lane2_machine_ini`, `lane2_boot_login`: SYSTEM starts the
swapper, logs out, logs in again as SYSTEM on terminal 1), run in WSL; no real ND hardware. The keys were sent
with `nd-session.sh keys` at the `@` prompt, each group followed by a wait for 3 quiet seconds, so the groups
below reached the machine one at a time. The bytes are from the raw console log (`session.log`): `\r` CR, `\n`
LF, `\a` BELL, `\b` BS. The @ prompt reads its line with S3CP's EDIT (013-S3SCP 026060); MONED is the same code
entered with T 1 (NDInsight `.../re/command-processor/S3CP-PARSER/EDIT.md`). This settles the four parts of
sintranx BUGS.md S65 that were not measured at the @ prompt.

## 1. A line reaching index 150B

Carve: CWRIT 027245-027313 (`segments-ref/013-S3SCP/013-S3SCP.asm`): `SAT 150; SKP IF DX MGRE ST` after the
store; at index 150 (the 105th byte) the message goes out through B-35 and the line starts again. MONED was
measured in `moned-long-line-escape-lane2-2026-12-10.md` section 1; the @ prompt gives the same.

| # | Keys at `@`, in groups | Lane 2 printed | The line run |
|---|---|---|---|
| A1 | 104 X; X; `GET-TERMINAL-TYPE ,` RETURN | 105 X, `GET-TERMINAL-TYPE ,`, `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\nTERMINAL TYPE:       0\r\n@` | GET-TERMINAL-TYPE , |
| A2 | 103 X; `AB`; RETURN | 103 X, `AB`, `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\n@` | the empty line |
| A3 | 104 X; RETURN | 104 X, `\r\n`, `\r\nTOO LONG STRING\r\n`, then `\r\n@` | the empty line |
| A4 | 105 X; Y; Z; RETURN | 105 X, Y, Z, nothing more until RETURN; `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\n"YZ"\r\nNO SUCH FILE NAME\r\n\r\n@` | YZ |
| A5 | 103 X; TAB; RETURN | 103 X, `\a` for the TAB (why was not read), then `\r\n"XXX...X"` (103 X) `\r\nTOO LONG PARAMETER\r\n\r\n@` | the 103 X |
| A6 | 105 X; CTRL-A; RETURN | 105 X; at CTRL-A `\r\nTOO LONG STRING\r\n\a`; at RETURN `\r\n\r\n@` | the empty line |
| C1 | 105 X; Y; CTRL-A; RETURN (second boot) | 105 X, Y; at CTRL-A `\r\nTOO LONG STRING\r\n^`; at RETURN `\r\n\r\n@` | the empty line |
| C5 | 105 X; Y; CTRL-Q; RETURN (second boot) | 105 X, Y; at CTRL-Q `\r\nTOO LONG STRING\r\n_\r\n`; at RETURN `\r\n\r\n@` | the empty line |

An empty line at `@` prints `\r\n@` after RETURN's CR LF; a command line prints its own `\r\n` first.

So, as in MONED: the 105th typed byte is not kept and the line starts again; the message waits while typed
characters come (the driver echoes them), and comes out before RETURN's CR LF; a RETURN as the 105th byte
prints CR LF, the message, and gives the empty line. New: CTRL-A and CTRL-Q after a cut print the message
first, then their own output, and the message is not printed again at RETURN. Not measured: other control
keys after a cut, a second cut in one line, a control key storing the byte at index 150.

## 2. The terminal driver's echo of the character read after CTRL-O, -P, -V, -X, -Z

Each case after the line `ABCDEFG` (answered `"ABCDEFG"` NO SUCH FILE NAME), so the old line is `ABCDEFG`.

| Keys | Lane 2 printed, key by key | CTRL-R then printed |
|---|---|---|
| CTRL-O; D | nothing; `ABC` | `\nDEFG\r\nABC` |
| CTRL-P; D | nothing; `%%%` | `\nDEFG\r\n` |
| CTRL-X; D | nothing; `%%%%` | `\nEFG\r\n` |
| CTRL-Z; D | nothing; `ABCD` | `\nEFG\r\nABCD` |
| CTRL-V; a; CTRL-V; CTRL-B | nothing; `A`; nothing; `&B` | `\nCDEFG\r\nA` and the byte 002 |

So the driver does not echo the character read after any of the five keys: only EDIT's own output shows (CTRL-V
a printed `A` once, the upper-case character EDIT's TCO 026527 prints). CTRL-R begins with LF, as ndmonlib's
port already prints. CTRL-Q on an empty line printed `\a`, on a line with text `_\r\n`.

## 3. The display form of CTRL-A, -Q, -W

VDUTT 026655: `LDX ,B -146; LDA ,X -17; BSKP ONE 150 DA; ... BSKP ONE 160 DA`: bits 13 and 14 of word -17 of
the terminal's input datafield. ND-60.112.01 (Appendix A, DTxxR) names word -17 CTTYP, the terminal type; the
VTM programming guide (ND-30.003.7, "CTYTP") gives bit 13 BS handled, bit 14 VDU. The table of ND terminal
types (Monitor Calls, page 638) gives model 103, Tandberg TDV 2200/9S 25 NOTIS, as CTTYP 166147B.

| Set before | GET-TERMINAL-TYPE , | `ABC`, CTRL-A, CTRL-W, CTRL-Q |
|---|---|---|
| nothing (log-in) | `0` | `^`, `\`, `\a` |
| `SET-TERMINAL-TYPE ,,103` | `0` | `^`, `\`, `\a` |
| `SET-TERMINAL-TYPE ,103` (second boot) | `103` | `^`, `\`, `\a` |
| `SET-TERMINAL-TYPE`, RETURN, `166147B` | `- 5017` (166147B) | `\b \b`, `\b \b\b \b`, `\a` |

After 166147B, `ABC` then CTRL-Q printed `\b \b\b \b\b \b`. So the display form comes from the whole type word
SET-TERMINAL-TYPE stores, with bits 13 and 14 set; the model number alone (`,103`) does not set them. The form
`,,103` changed nothing (GET-TERMINAL-TYPE stayed 0).

## 4. Lower case

| Set before | `abc` echoed | CTRL-R showed the new line as |
|---|---|---|
| nothing (log-in) | `abc` | `ABC` |
| `TERMINAL-MODE NO,,,` | `abc` | `ABC` |
| `TERMINAL-MODE YES,,,` | `ABC` | `ABC` |
| `SET-TERMINAL-TYPE` 166147B | `abc` | `ABC` |

`get-terminal-type ,` typed in lower case ran. So none of these keeps lower case in EDIT's line (ETCI 027160:
terminal word 3 bit 5 and word -22 bit 7). TERMINAL-MODE YES makes the driver change the case when the key is
typed (the echo is upper case). Word 3 is TYPRING; bit 5 is 5TERM, set on every terminal (ND-60.112.01, "Bits
in TYPRING"). Word -22 in the DTxxR layout of ND-60.112.01 falls in PBRK7 (-31 to -22); what sets its bit 7 on
this system was not found and not measured.

## 5. In ndmonlib

Built (ndmonlib BUGS.md M114): the echo of section 2 (no driver echo for the character after the five keys,
in the editor); the cut of section 1 with CTRL-A, CTRL-Q (and CTRL-K, the same entry 026360) after a cut, for
any front end that sets MonLineEdit.cut_long, the other cases stopping by name; `mon_edit_display_type` for
section 3, used by MONED from the own terminal's type word. Not built: lower case kept (section 4); sintranx's
@ prompt sets neither cut_long nor display from the type word yet (sintranx BUGS.md S65).
