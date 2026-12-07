# The TAD driver's messages on the wire (2026-12-07)

ndmonlib BUGS M80 item 2: SINTRAN's TAD driver runs on level 10, so its XMSG calls are not in the guest
MON trace. Here a TAD session was taken over an HDLC link instead, so every message between the TAD's
port and the caller's port crossed a TCP line and was logged byte for byte. Measured by Claude for the
owner; no real ND hardware.

## Setup

- Lane 2: SINTRAN III VSX/500 L on nd100x (07fa191), a private copy of `ND5000.IMG` (the original pack
  only read), the machine of `tools/image/lane2-nd100.sh` plus `[controller.hdlc.1]` mode server,
  port 5842. Console: `tools/image/nd-session.sh`, user SYSTEM on terminal 1.
- On the console: `SET-AVAILABLE`; in `XMSG-COMMAND`: `DEFINE-LOCAL-SYSTEM 100`,
  `DEFINE-REMOTE-NAME 100,LANE2,100`, `DEF-REMOTE,,D901 901`, `START-LINK,1360,,,-1,,`,
  `DEFINE-FRIEND-SYSTEM` `D901`; then `START-TADADM`.
- The other end: libxmsg's `host_tad_telnet` example (ndmonlib `external/libxmsg` 1db3a8b, built in a
  temp folder, not changed), as node 901, `--mode direct --system LANE2`. It plays the role of
  CONNECT-TO: each telnet client becomes one TAD session on LANE2. Between it and nd100x a small TCP
  relay wrote every read in hex; the frames below are those bytes, HDLC-unescaped. A throw-away
  telnet client typed the keys. The relay, the client and the decoder are not kept.
- Three sessions: TAD 768, 769, 770 (round-robin, as on 2026-12-07).

**Not the same caller as the earlier measurement.** The caller here is libxmsg, not SINTRAN's
CONNECT-TO. Everything the caller SENT is libxmsg's choice; what the TAD driver and TADADM sent back
is SINTRAN's. Where libxmsg sends differently from CONNECT-TO (section 5), that is said.

Frame header fields (sub-header offsets as in `xmsg-remote-hdlc-2026-12-06.md`): frame flags, role,
destination system:port word, source system:port word. Bodies are hex.

## 1. Connect (session 3, TAD 770)

```
901->100 ff 86 role E4  100:0000 <- 901:00A9  00 41 00 11 FF 07 "*TADADM" 00 FE 05 "LANE2"   routed letter to XROUT
100->901 ff 86 role 40  901:00A9 <- 100:03C1  00 41 00 08 01 02 00 00 02 02 00 0A             TADADM: busy 0, free 10
901->100 ff 86 role 84  100:03C1 <- 901:00A9  00 00 00 09 06 00 1B 00 1C 01 00 FF 00          7CORQ, short form
100->901 ff 86 role 40  901:00A9 <- 100:03C1  00 00 00 18 00 07 05 00 00 64 04 2B 1F 03 4C 00 00 00
                                              0B 02 03 02 15 02 01 08 FF 00                     7CORS: 100:042B, 7LUN 0302h = 770, 7FBSI 0108h = 264
100->901 ff 92 role 00  901:00A9 <- 100:042B  00 00 00 02 18 00                                driver: 7DUMM
901->100 ff 86 role 84  100:042B <- 901:00A9  00 00 00 0F 0C 01 08 0D 02 00 00 0F 01 1B 1F 03 4C 01 04
                                              7TMOD 08, 7TTYP 0000, 7DESC 1Bh (ESC), 7OPSV 4C 01 04
```

TADADM answers from its port (word 03C1h here); from 7CORS on, the TAD's port (042Bh) talks. The
TAD port word was different in each session (0464h, 040Ah, 042Bh).

## 2. ESCAPE and the banner

The caller sends 7ESCA; the driver answers 7ESRS, then sends 7RESE twice, each answered 7RECO (twice at ENTER in all three sessions; once inside a program, section 4); then
the banner arrives in one data letter:

```
901->100 ff 82 role 94  00 00 00 02 08 00       7ESCA
100->901 ff 86 role 00  00 00 00 02 20 00       7ESRS (escape response)
100->901 ff 96 role 00  00 00 00 02 16 00       7RESE
901->100 ff 96 role 94  00 00 00 02 17 00       7RECO
100->901 ff 92 role 00  00 00 00 02 16 00       7RESE (second)
901->100 ff 96 role 94  00 00 00 02 17 00       7RECO
100->901 ff 96 role 00  00 00 00 78  00 | 04 03 01 00 00 | 00 | 03 01 01 | 01 5C <92 bytes text> |
                        13 02 00 02 | 01 08 0D 0A "ENTER " | 02 00
```

The chain of a host data letter: after the 4-byte head (`00 00`, length), messages
`type, count, count bytes`; a lone `00` before a message is fill to a word boundary. Above:
7BMMX `01 0000` (break strategy 1, BRKMAX 0), 7ECKM `01` (echo strategy 1), 7BDAT 92 bytes
(CR LF, date, `SINTRAN III - VSX/500 L`, `--- RETROCORE EMULATED L ---`, CR LF), 7SYCN `0002`, 7BDAT
`CR LF ENTER `, 7RFI (no data).

## 3. Log-in, typed text and output

```
901->100  00 00 00 09 01 07 53 59 53 D4 C5 4D 8D          7BDAT "SYSTEM" CR, even parity in bit 7 (libxmsg)
100->901  00 00 00 0B 01 02 0D 0A 13 02 00 03 0E 01 00    7BDAT CR LF; 7SYCN 0003; 7CESC 00
901->100  00 00 00 02 21 00                               7CERS
100->901  00 00 00 12 01 0A "PASSWORD: " 00 03 01 FF 02 00   7BDAT; 7ECKM FFh; 7RFI
901->100  00 00 00 03 01 01 8D                            7BDAT CR
100->901  00 00 00 13 01 02 0D 0A 00 03 01 01 01 02 "OK" 13 02 00 06 0E 01 01
                                                          7BDAT CR LF; 7ECKM 01; 7BDAT "OK"; 7SYCN 0006; 7CESC 01
901->100  00 00 00 02 21 00                               7CERS
100->901  00 00 00 0E 01 02 0D 0A 13 02 00 0A 01 02 "R@" 02 00
                                                          7BDAT CR LF; 7SYCN 000A; 7BDAT "R@"; 7RFI
901->100  00 00 00 0C 01 0A D7 48 CF 2D C9 53 2D CF 4E 8D  7BDAT "WHO-IS-ON" CR
100->901  00 00 00 50 01 43 <67 bytes: CR LF CR LF, the three WHO-IS-ON lines> 00 13 02 00 0A 01 02 "R@" 02 00
```

- Typed characters go in one 7BDAT per line, after a 7RFI. The host never echoes them (libxmsg echoes
  locally, from the 7ECKM it got).
- 7CESC data: `00` while the password is read, `01` after `OK` and again after `--EXIT--`. Each 7CESC
  was answered with 7CERS by libxmsg (once with 7DUMM, after `--EXIT--`).
- 7SYCN values seen: 0002 (at ENTER), 0003 (after the name), 0006 (after OK), 000A (before each
  `R@`), 000C (before `ILLEGAL PARAMETER`), 000B (after `--EXIT--`).
- The longest output letter: 0x78 bytes after the head; the word at frame offset 12 (libxmsg calls it
  F2) was 0108h (264) on every TAD-port data frame, 0008 on 7ESCA/7ESRS, 0400h to and from TADADM.
  Its meaning: NOT VALIDATED.

## 4. ESCAPE inside a program, and with escape off

- ESCAPE at `INTERVAL(SEC.): ` of TERMINAL-STATUS (session 2): `08` -> `20`, then only ONE `16` -> `17`, then
  `01 02 0D 0A 13 02 00 0A 01 02 "R@" 02 00`. The program was stopped and the prompt came back.
- ESCAPE at `PASSWORD: ` (7CESC 00 in force, session 3): `08` -> **`00 00 00 02 29 00` (7EDRS, escape
  disabled response)**, no 7RESE; libxmsg answered `18 00`. The password prompt stayed; CR then logged
  in.

## 5. Log-out and disconnect

```
901->100  00 00 00 09 01 07 CC CF 47 CF 55 D4 8D          7BDAT "LOGOUT" CR
100->901  00 00 00 27 01 22 0D 0A <date> 0E 01 00          7BDAT; 7CESC 00
901->100  00 00 00 02 21 00                               7CERS
100->901  00 00 00 0D 00 04 03 00 00 00 00 03 01 00 0E 01 00   7BMMX 00 0000; 7ECKM 00; 7CESC 00
901->100  00 00 00 02 21 00                               7CERS
100->901  00 00 00 12 01 0C 0D 0A "--EXIT--" 0D 0A 13 02 00 0B   7BDAT; 7SYCN 000B (logged out)
100->901  00 00 00 03 0E 01 01                            7CESC 01
901->100  00 00 00 02 18 00                               7DUMM
901->100  ff 82 role 94  00 00 00 02 09 00                7DCON (libxmsg hangs up after 000B)
```

No answer to 7DCON came; `@TADADM` afterwards showed every TAD `Discon`. In session 1 the telnet
client went away while logged in: libxmsg sent 7DCON the same way.

From TADADM's port (not the TAD's), header only, frame flags 82, role 54: `00 00 00 02 FD 00`
(7POLL). Seen 3.2 s after the `INTERVAL` prompt (session 1) and 6.9 s after an escape (session 2);
nothing was sent back. 7WHO (FCh) was **not** sent to this remote caller in any session (on
2026-12-07, with CONNECT-TO on the same system, TADADM sent FCh after the log-in).

Differences between this caller and CONNECT-TO (from `tad-login-lane2-2026-12-07.md`): libxmsg sends
7ESCA at once after its 7TMOD chain, where CONNECT-TO sends `26 00` (7NWRE); libxmsg never sent 7NWRE.

## 6. The type bytes and their names

Values from NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-1-LIST.SYMB.TXT` (octal there); use from the
L driver `SINTRAN/NPL-SOURCE/NPL/MP-P2-TAD.NPL` (input side) and `RP-P2-TAD.NPL` (output side), J:
`SINTRAN/NPL-SOURCE-2/NPL-CLEAN/20-COS-TAD-POF-CODE.NPL` and `06-COS-TAD-RES-CODE.NPL`.

| Hex | Symbol (line) | Source | Seen here |
|---|---|---|---|
| 01 | 7BDAT=1 (1290) | MP 508 `IF CURMES=7BDAT GO DATRES % DATA MESSAGE` | text both ways |
| 02 | 7RFI=2 (1534) | RP 1120-1195 SNDRFI `A:=7RFI ... % GENERATE RFI` | host, last in a letter that wants input |
| 03 | 7ECKM=3 (1554) | RP 750 BDECHO "SEND ECHO-MESSAGE", byte = echo strategy | 01, FF (password), 00 (log-out) |
| 04 | 7BMMX=4 (1341) | RP 783 BDBREA "SEND BREAK-MESSAGE", byte strategy + word BRKMAX | `01 0000` at ENTER, `00 0000` at log-out |
| 08 | 7ESCA=10B (1405) | MP 329 `BDESC=7ESCA % ESCAPE-MESSAGE`, ESCDIS 602 | caller |
| 09 | 7DCON=11B (1563) | MP 331 `BDDIS=7DCON % DISCONNECT-MESSAGE`, 627 `GO DSTOTA` | caller |
| 0B | 7LUN=13B (1564) | element in 7CORS | TAD number |
| 0C | 7TMOD=14B (1474) | MP 509 `% TMODE-MESSAGE`, BDTMOD | caller, 08 |
| 0D | 7TTYP=15B (1190) | MP 512 `% TTYPE-MESSAGE` | caller, 0000 |
| 0E | 7CESC=16B (1447) | RP 911 CCESC/CMESC; byte 0 when DFLAG bit 5IESC set (escape off), 1 otherwise; waits for 7CERS when the program is the TAD's own | 00 / 01 |
| 0F | 7DESC=17B (1448) | MP 518 `% DEF-ESC MESSAGE` | caller, 1Bh |
| 13 | 7SYCN=23B (1565) | RP 601 CTOBAD control 23: `7SYCN`, a data word | host, see section 3 |
| 15 | 7FBSI=25B (1536) | element in 7CORS | 0108h |
| 16 | 7RESE=26B (1489) | RP 558 CTIBAD clear input buffer: `7RESE ... 7RECO; CALL SNDWT % SEND RESET AND WAIT FOR RESPONSE` | host, twice after each escape |
| 17 | 7RECO=27B (1568) | MP 333 `RESCF=7RECO % RESET-CONF MESSAGE` | caller |
| 18 | 7DUMM=30B (1555) | MP 328 `EBUFF=7DUMM % DUMMY-MESSAGE 0 (EMPTY BUFFER`; sent at bind, MP 402 `TAD:=DMMES ... XFWHD`; J POF 1158 `DMMES:=(7DUMM\0,0,2)` | host after 7CORS; libxmsg as a reply |
| 1F | 7OPSV=37B (1324) | MP 524 `IF A=7OPSV ... BDOPSV` | caller, `4C 01 04` |
| 20 | 7ESRS=40B (1272) | J POF 1160 `ERESP:=(7ESRS\0,0,2) % ESCAPE RESPONSE BUFFER`; MP 616 | host after 7ESCA |
| 21 | 7CERS=41B (1273) | MP 332 `CESCR=7CERS % CESC-RESP MESSAGE` | caller, after each 7CESC |
| 26 | 7NWRE=46B (1490) | MP 334 `NWREM=7NWRE % NOWAIT RESTART MESSAGE`; MP 477 the driver sends it back to the partner and restarts the user | NOT MEASURED on the wire (libxmsg does not send it) |
| 29 | 7EDRS=51B (1275) | J POF 1161 `EDRSP:=(7EDRS\0,0,2) % ESCAPE RESPONSE ESCAPE DISABLED`; MP 620 | host, ESCAPE at PASSWORD |
| FC | 7WHO=374B (1570) | TADADM | not sent to this caller |
| FD | 7POLL=375B (1547) | TADADM | from TADADM's port, section 5 |

(MP = MP-P2-TAD.NPL, RP = RP-P2-TAD.NPL, line numbers in those files; symbol lines in SYMBOL-1-LIST.)

## 7. Still open

- 7NWRE (26h) on the wire and the driver's reply: needs a caller that sends it (CONNECT-TO does).
- Why TADADM sends 7WHO to a caller on its own system but not to one over the link; when 7POLL is sent
  (two timings only).
- The 7SYCN values' meaning beyond the order seen; the 7OPSV and 7TMOD data; the frame word at offset 12.
- Input longer than one line, input before 7RFI, and a break character other than CR: in session 2 the
  keys `a b DEL c CR` went as one 7BDAT `01 03 E1 E2 FF` (a, b, DEL) and the rest was never sent - the
  host sent no 7RFI after it and libxmsg waited. Whose behaviour that is: NOT MEASURED.
- A session from SINTRAN's own CONNECT-TO over the link (a second SINTRAN machine): NOT MEASURED.
