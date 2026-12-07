# TAD session: the keys `a b DEL c CR` on the wire (2026-12-07)

Question from the hdlcgw session (libxmsg `extras/BUGS.md` B2): after libxmsg's asker sent the keys
`a b DEL c CR` as one 7BDAT `01 03 E1 E2 FF`, SINTRAN sent no further 7RFI and the session hung
(`tad-driver-wire-2026-12-07.md` section 7). Measured by Claude for the owner; no real ND hardware.

## Setup

As `tad-driver-wire-2026-12-07.md`: lane 2 (nd100x 07fa191, SINTRAN III VSX/500 L) on a private copy of
`ND5000.IMG`, `[controller.hdlc.1]` mode server port 5842, `SET-AVAILABLE`, the same XMSG-COMMAND lines,
`START-TADADM`. libxmsg 1db3a8b `examples/host_tad_telnet` built unchanged in a temp folder, node 901,
`--mode direct --system LANE2`, dialling a logging TCP relay (port 5843 -> 5842). A small telnet client
logged in as SYSTEM and typed the keys. Times below are seconds from the frame that carried the keys.
Frame layout as in `xmsg-remote-hdlc-2026-12-06.md`; only the data part of the TAD letters is shown,
and the XMSG acknowledgement frames (`21 13 00 03 ...`) are left out unless they matter.

## 1. The cases

| Case | Where | Keys sent by the telnet client | Tries | Hang |
|---|---|---|---|---|
| A | `@` prompt | one key per write, 0.3 s apart | 1 | no |
| B | `@` prompt | all five in one write | 3 | no |
| C | XMSG-COMMAND, `X-C:` | all five in one write | 3 | no |
| D | TERMINAL-STATUS, `TERMINAL NUMBER: ` | all five in one write | 1 | no |
| E | TERMINAL-STATUS, `INTERVAL(SEC.): ` | all five in one write | 1 | no |
| F | `@`, typed ahead | `TERMINAL-STATUS` CR and the keys in one write, before the prompt | 3 | 1 of 3 failed in libxmsg, see section 3 |

Each session was watched for at least 60 s after the keys (62 to 70 s), then the client hung up and
libxmsg sent 7DCON (`09 00`). In no case did SINTRAN fail to send the next 7RFI.

## 2. What SINTRAN does with `a b DEL` (case B, the same in C, D, E)

```
2.086 901->100  00 00 00 05 01 03 E1 E2 FF       7BDAT a b DEL (even parity, libxmsg)
2.187 100->901  00 00 00 06 01 01 5E 00 02 00    7BDAT "^"; fill; 7RFI
2.187 901->100  00 00 00 04 01 02 63 8D          7BDAT c CR
2.287 100->901  00 00 00 30 01 06 0D 0A 22 41 43 22 13 02 00 0C 01 17 0D 0A "NO SUCH FILE NAME" 0D 0A 0D 0A
                00 13 02 00 0A 01 02 52 40 02 00 7BDAT CR LF "AC"; 7SYCN 000C; 7BDAT; 7SYCN 000A; 7BDAT "R@"; 7RFI
```

- The host answers the three bytes in 0.1 s with 7BDAT `5E` ("^") and a 7RFI. DEL removed `b`: the
  command read was `AC`.
- libxmsg held `c CR` back until that 7RFI and then sent it as its own 7BDAT.
- Case A (one key per write): each key went as its own 7BDAT and each was answered with `02 00` (7RFI);
  DEL got `01 01 5E 00 02 00` there too.
- C: `** Command not recognised **` then `X-C:` and 7RFI. D and E: `ILLEGAL PARAMETER`, `R@`, 7RFI.
- 7POLL (`FD 00`, from TADADM's port) came 3 to 57 s after the keys; nothing was sent back to it.

## 3. Case F: libxmsg gave up, SINTRAN did not stop

Try 1 of 3 (tries 2 and 3 ended like case D):

```
0.103 901->100 seq A7  01 10 D4 C5 D2 4D C9 4E 41 CC 2D 53 D4 41 D4 55 53 8D   7BDAT "TERMINAL-STATUS" CR
0.204 100->901 ack A7
0.204 100->901 seq B7  01 13 0D 0A "TERMINAL NUMBER: " 00 02 00                  7BDAT; 7RFI
0.204 901->100 seq A8  01 03 E1 E2 FF
0.305 100->901 ack A8
0.305 100->901 seq B8  01 01 5E 00 02 00
0.305 901->100 seq A9  01 02 63 8D
            (telnet client receives "<session failed, error -6>" 11 ms after A9 left)
0.406 100->901 ack A9
0.406 100->901 seq B9  ... "ILLEGAL PARAMETER" ... "R@" 02 00
0.406 901->100 21 13 00 07 00 64 03 85 00 B9 FF ED   (type 07 to letter B9, word FFEDh)
```

libxmsg's log: `frame 0x00A9 not acknowledged in 10000 ms`, then `asker running -> failed (error -6)`.
The relay shows that frame A9 left 11 ms before the failure and SINTRAN acknowledged it 0.1 s after.
In the session before (case E), SINTRAN had sent a letter numbered A9 and libxmsg acknowledged it
70 s earlier. That the two A9 numbers are connected: GUESS, NOT VALIDATED (libxmsg's code was not read).
Type 07 with FFEDh is libxmsg's own error frame, explained by the hdlcgw session from the libxmsg code
(verified by them; the line below was read here too): the asker had given up, so its port had no
owner, and libxmsg's node answers data to a port nobody owns with a bare error frame carrying XEIMA
(FFEDh = -19) and no acknowledgement (libxmsg 416bd18 `src/libxmsg/xmsg/xmsg_node.c` line 804, under
`cfg.reject_closed_ports`, on by default). What the name XEIMA means is not checked against the manual.

### 3a. Case F again with libxmsg 416bd18 (the timer fix)

Same setup, except: nd100x ca834cd, HDLC port 5872, relay 5873 -> 5872, `host_tad_telnet` built
unchanged from libxmsg main 416bd18. Six case-F tries and one case-B control, each held 62 s.

- In all six case-F tries libxmsg did not give up: no "not acknowledged", no error -6, every session
  ended `running -> closing (error 0)` when the client hung up. No type-07 / FFEDh frame in the whole
  capture.
- SINTRAN answered the same in every try: "TERMINAL NUMBER: " + 7RFI, then `5E` + 7RFI to `E1 E2 FF`,
  then `ILLEGAL PARAMETER`, `R@`, 7RFI to `63 8D`. Each answer came 0.1 s after the letter.
- Try 6 (times from the client's write; libxmsg's Flags1 low byte as "seq"):

```
0.101 901->100 seq 62  01 10 D4 C5 D2 4D C9 4E 41 CC 2D 53 D4 41 D4 55 53 8D   7BDAT "TERMINAL-STATUS" CR
0.201 100->901 ack 62; seq 68  01 13 0D 0A "TERMINAL NUMBER: " 00 02 00
0.202 901->100 seq 63  01 03 E1 E2 FF
0.302 100->901 ack 63; seq 69  01 01 5E 00 02 00
0.303 901->100 seq 64  01 02 63 8D
0.404 100->901 ack 64; seq 6A  ... "ILLEGAL PARAMETER" ... "R@" 02 00
```

  Tries 1 to 5 are the same to within 2 ms; libxmsg's numbers were 0D-0F, 1E-20, 2F-31, 40-42, 51-53.
- Control (case B at `@`): `E1 E2 FF` -> `5E` + 7RFI at 0.101 s, `63 8D` -> `"AC"`
  `NO SUCH FILE NAME`, `R@`, 7RFI at 0.202 s. No failure.
- Not covered: libxmsg's numbers stayed between 0B and 7B, so the number A9 of the failed try was not
  reached. Whether the number matters is NOT VALIDATED.

## 4. CONNECT-TO between two lane-2 machines: NOT MEASURED

A second nd100x (`[controller.hdlc.1]` mode client to the relay, its own private pack copy) booted and
the LAPB link came up (SABM/UA both ways), but it could not be given another system number:

- `LIST-GENERATION-VARIABLES` on the pack shows `M00  0  100  LANE2`: system 100 is in the XMSG
  generation. `DEFINE-LOCAL-SYSTEM 200` answers `Local system number already defined`, before and
  after `SET-AVAILABLE`, and after `STOP-XMSG` / `START-XMSG` in SINTRAN-SERVICE-PROGRAM. (On the
  first machine `DEFINE-LOCAL-SYSTEM 100` answers `Ok` because it is the same number.)
- With both machines 100, `DEFINE-FRIEND-SYSTEM LANE2` answers `Illegal system number parameter` and
  `LIST-ROUTING-INFO` shows `*->100->100->... *Loop suspected*`.
- Changing the name entry in the pack copy (`00 64 00 01 00 05 "LANE2"` -> 200 "LANEB") only turned
  the name into `?Name?`; the number stayed 100. Where the generation keeps the number was not found.

So what CONNECT-TO sends for the same keys over a link (one 7BDAT or several, and whether DEL splits
it) is NOT MEASURED. What it needs: the place of the XMSG local system number in the pack (or in
memory) found by carving, so a second pack copy can be system 200.

## 5. Answers

1. Which reader: the `@` command reader, XMSG-COMMAND's `X-C:`, TERMINAL-STATUS's two number prompts.
2. Waited 62 to 70 s after the keys in every case.
3. Not reproduced: 0 hangs in 9 tries with the keys at a prompt (cases A to E); in every one SINTRAN
   sent 7RFI 0.1 s after `E1 E2 FF`. With the keys typed ahead (case F), 1 of 3 sessions failed on
   libxmsg's side (section 3) while SINTRAN went on answering. With libxmsg 416bd18, 0 of 6 case-F
   sessions failed (section 3a).
4. Same at `@` and inside programs: yes, the same `01 01 5E 00 02 00` answer.
5. CONNECT-TO comparison: NOT MEASURED (section 4).

## 6. BS (08h) and CTRL-A (01h) at `@` over a TAD session (libxmsg BUGS B3)

Question: over a TAD session, does SINTRAN send BS's copied text and CTRL-A's `^` back as 7BDAT data?
On the console BS copies the rest of the previous line and CTRL-A echoes `^`
(`terminal-settings-program-end-2026-12-07.md`, last section).

Setup as 3a, except: nd100x binary of 2026-12-06 19:58 (which commit it was built from is not
recorded; the checkout HEAD 479a0c0 is newer), a fresh private copy of `ND5000.IMG` (md5 `7fa5fbba...`),
HDLC port 5874, relay 5875 -> 5874, `host_tad_telnet` built unchanged from libxmsg main 9773f7c
(2026-12-07 20:46, "console: no local echo for DEL in a session"), `--esc-ms 0`, telnet on 5876. One
session (TAD 768), logged in as SYSTEM. Before each case `WHO-IS-ON` CR was typed, so the previous
line is `WHO-IS-ON`. Times are seconds from the letter that carried the key; only the data part of
the TAD letters is shown (sender's length byte first), XMSG acknowledgements left out. libxmsg sends
the keys with even parity in bit 7.

### Case 1: `a b BS c CR`, one key per write

```
0.000 901->100  03 01 01 E1           7BDAT "a"
0.100 100->901  02 02 00              7RFI, no data
2.003 901->100  03 01 01 E2           7BDAT "b"
2.104 100->901  02 02 00              7RFI, no data
4.008 901->100  03 01 01 88           7BDAT BS
4.108 100->901  0C 01 07 4F 2D 49 53 2D 4F 4E 00 02 00
                                      7BDAT "O-IS-ON" + 7RFI
6.112 901->100  03 01 01 63           7BDAT "c"
6.213 100->901  02 02 00              7RFI, no data
8.117 901->100  03 01 01 8D           7BDAT CR
8.217 100->901  38 01 0E 0D 0A 22 41 42 4F 2D 49 53 2D 4F 4E 43 22 13 02 00 0C 01 17 0D 0A
                "NO SUCH FILE NAME" 0D 0A 0D 0A 00 13 02 00 0A 01 02 52 40 02 00
                                      CR LF "ABO-IS-ONC" ... NO SUCH FILE NAME ... "R@" 7RFI
```

Line read: `ABO-IS-ONC` (`ab` + `WHO-IS-ON` from column 3 + `c`).

### Case 2: `a b CTRL-A c CR`, one key per write

```
0.000 901->100  03 01 01 E1           7BDAT "a"
0.101 100->901  02 02 00              7RFI
2.004 901->100  03 01 01 E2           7BDAT "b"
2.105 100->901  02 02 00              7RFI
4.008 901->100  03 01 01 81           7BDAT CTRL-A
4.109 100->901  06 01 01 5E 00 02 00  7BDAT "^" + 7RFI
6.113 901->100  03 01 01 63           7BDAT "c"
6.213 100->901  02 02 00              7RFI
8.117 901->100  03 01 01 8D           7BDAT CR
8.217 100->901  30 01 06 0D 0A 22 41 43 22 13 02 00 0C 01 17 0D 0A "NO SUCH FILE NAME" ...
                                      CR LF "AC" ... "R@" 7RFI
```

Line read: `AC`. Between "a" and "b" SINTRAN also sent one 6-byte letter to another port of ours
(`02 FD 00`, 0.9 s after "a"); what it is was NOT VALIDATED.

### Case 3: `a b BS c CR` in one write

libxmsg did not send the write as one letter: it sent `a b BS`, waited for SINTRAN's answer, then
sent `c CR` (libxmsg's choice, not SINTRAN's).

```
0.000 901->100  05 01 03 E1 E2 88     7BDAT "a" "b" BS
0.100 100->901  0C 01 07 4F 2D 49 53 2D 4F 4E 00 02 00
                                      7BDAT "O-IS-ON" + 7RFI
0.100 901->100  04 01 02 63 8D        7BDAT "c" CR
0.200 100->901  38 01 0E 0D 0A 22 41 42 4F 2D 49 53 2D 4F 4E 43 22 ... 52 40 02 00
                                      CR LF "ABO-IS-ONC" ... "R@" 7RFI
```

Line read: `ABO-IS-ONC`, the same as case 1.

### Rule

Over a TAD session at `@` SINTRAN does NOT echo ordinary letters (7RFI with no data), but it DOES
send as 7BDAT data the text that BS copies from the previous line (`O-IS-ON`, no BS and no
backspace bytes of its own) and the `^` for CTRL-A, each followed by 7RFI in the same letter, 0.1 s
after the key. This is the same as the console. Not measured: BS with nothing left to copy (BEL on
the console), CTRL-A on an empty line, a typed-ahead `c CR` in the same letter as the BS (libxmsg did
not send it that way), and readers other than `@`: NOT MEASURED. The telnet client also received
`08 20 08` for BS and `01` for CTRL-A; those bytes are not on the HDLC wire, so they come from
libxmsg's side.
