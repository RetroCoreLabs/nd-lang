# A long line and ESCAPE inside MONED (a program's device-0 read), on lane 2 (2026-12-10)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), a private copy of the base pack (`ND5000.IMG`, only
read), logged in as SYSTEM on terminal 1, by an AI session in WSL; no real ND hardware. Two boots, each a
scratch copy of `tools/image/lane2-cosmos-user.sh` (the same machine, log-in and XMSG set-up: SET-AVAILABLE,
XMSG-COMMAND DEFINE-LOCAL-SYSTEM 100 and DEFINE-REMOTE-NAME 100,LANE2,100, START-TADADM), then
`COS-CONN-TO-E02` (put on the pack copy with ndtool) and the keys below at its `C-T:` prompt, which reads each
line with 1B on device 0, read by SINTRAN III's MONED (`cosmos-ct-echo-xfm2p-lane2-2026-12-09.md` section 6).
Keys were sent with `nd-session.sh keys`, each group followed by a wait for 2 to 6 quiet seconds, so the
groups below reached the machine one at a time. The bytes are from the raw console log (`session.log`).
This closes the two cases section 4 of `moned-keys-lane2-2026-12-09.md` left open.

## 1. A line reaching index 150B

The carve (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/013-S3SCP/013-S3SCP.asm`,
CWRIT 027245-027313; EDIT stores every typed character through CWRIT, EDIT.md section 2): the byte is stored at
the index B-145 had, then `SAT 150; SKP IF DX MGRE ST`: at index 150 (104 decimal, the 105th byte) a message is
printed through B-35, a CR is stored at index 0 and B-145 is set to 0, so the line starts again. Which message
and when it shows were not read; lane 2 shows both.

| # | Keys at `C-T:`, in groups | Lane 2 printed, after `C-T: ` | The program got |
|---|---|---|---|
| A | 104 X; X; `EXIT` RETURN | 105 X, `EXIT`, `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\n@` | EXIT (it ended) |
| B | 105 X; `LIST-LOCAL-CHARACTER` RETURN | 105 X, `LIST-LOCAL-CHARAC`, the message with the echo of T E R mixed into it, `\r\n`, then `\r\nOCTAL VALUE OF LOCAL CHARACTER: 0` | LIST-LOCAL-CHARACTER |
| C | 103 X; `AB` RETURN | 103 X, `AB`, `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\nC-T: ` | an empty line (no answer) |
| D | 104 X; RETURN | 104 X, `\r\n`, `\r\nTOO LONG STRING\r\n`, then `\r\nC-T: ` | an empty line (no answer) |
| F | 105 X; Y; Z; RETURN (second boot) | 105 X, Y, Z, nothing more until RETURN; then `\r\nTOO LONG STRING\r\n`, `\r\n`, then `\r\nIllegal command\r\nC-T: ` | YZ |

COS-CONN-TO-E02 begins its prompt with `\r\n` (`\r\nC-T: `) and its answers too (`\r\nIllegal command`), and
SINTRAN III writes `\r\n@` after a program's end (`moned-keys-lane2-2026-12-09.md` section 1); the bytes left
in each row are MONED's.

So:
- The 105th byte typed (index 150) is not part of the line: the line starts again with the byte after it (A:
  EXIT ran; B: LIST-LOCAL-CHARACTER was answered; F: YZ was refused as YZ).
- The message is `\r\nTOO LONG STRING\r\n`. After a cut by a typed character it shows at the line's end, before
  RETURN's CR LF (F: nothing after Y and Z, each typed alone; C, A). When RETURN itself is the 105th byte it shows
  after RETURN's CR LF (D), and the line is empty.
- Why the message waits for the line's end after a typed character is not read (027263-027272 call through
  027334 with T 3 and through B-35). Not measured: a control key typed between the cut and RETURN, a second cut in
  one line, a control key (CTRL-C, CTRL-D, TAB, ...) storing the byte at index 150, the @ prompt's own line.

## 2. ESCAPE while MONED reads

| # | Keys at `C-T:` | Lane 2 printed, after `C-T: ` |
|---|---|---|
| E | `AB`; ESCAPE (first boot) | `AB`, then `\r\n@` |
| G | `AB`; ESCAPE (second boot) | the same |
| H | ESCAPE as the first key | `\r\n@` |

The program ended, with the `\r\n@` of every program end and nothing else: no `USER BREAK AT` line (an ESCAPE in
a 104B wait gave `USER BREAK AT 6B`, `type-ahead-2026-12-09.md` section 2 case f).

The next @ line: after E and G, a RETURN alone at the `@` gave `\r\n\r\nAMBIGUOUS COMMAND\r\n\r\n@`; after H, and
at an `@` with no ESCAPE before it (second boot, twice), a RETURN alone gave `\r\n\r\n@`. GUESS, NOT VALIDATED:
the `AB` typed before the ESCAPE ran as that line's command. Neither that nor how it would get there was read
or measured.

## 3. In ndmonlib

Built (ndmonlib BUGS.md M112): the cut and the message of section 1 for the measured cases, with the other
cases stopping by name; ESCAPE in MONED ends the program as at MON 0B, through the terminal driver's ESCAPE
step that 104B's wait uses, and stops by name with a 300B escape handler on (not measured). Not built: the
`AB` reaching the next @ line (section 2).
