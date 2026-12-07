# LOGOUT over a TAD session: every byte, and what CONNECT-TO shows (2026-12-08)

ndmonlib BUGS M80 and sintranx `src/docs/PLAN.md` Phase 1: ndmonlib's LOGOUT on a TAD sends a first
letter of CR LF and the date line, worked out from the 34-byte length in
`tad-driver-wire-2026-12-07.md` section 5, but its bytes had not been read; and the console text in
`tad-login-lane2-2026-12-07.md` section 2 shows only `--EXIT--` after `R@LOGOUT`. Measured by Claude for
the owner on lane 2; no real ND hardware.

## Setup

- Lane 2: SINTRAN III VSX/500 L on nd100x d937a02, a private copy of `ND5000.IMG` (md5 `7fa5fbba...`,
  the original only read), the machine of `tools/image/lane2-nd100.sh` plus `[controller.hdlc.1]` mode
  server, port 5890. The copy already holds `(SYSTEM)COS-CONN-TO-E02:PROG`. Console driven with nd100x
  `tools/nd100x_expect.py`, user SYSTEM on terminal 1. SINTRAN's clock: 16 DECEMBER 1988.
- Run 1 (the wire): `SET-AVAILABLE`; in `XMSG-COMMAND`: `DEFINE-LOCAL-SYSTEM 100`,
  `DEFINE-REMOTE-NAME 100,LANE2,100`, `DEF-REMOTE,,D901 901`, `START-LINK,1360,,,-1,,`,
  `DEFINE-FRIEND-SYSTEM D901`; then `START-TADADM`. libxmsg main 5fda2e1 `examples/host_tad_telnet`, built
  unchanged in a temp clone, node 901, `--peer 100 --system LANE2 --mode direct`, dialling a logging TCP
  relay (5891 -> 5890). A throw-away telnet client (port 5892) logged in as SYSTEM with an empty
  password and typed `LOGOUT` CR. One session, TAD 768. The relay, the client and the scripts are not kept.
- Run 2 (the screen): the same pack copy, no link; `SET-AVAILABLE`, the first two XMSG-COMMAND lines,
  `START-TADADM`, then `COS-CONN-TO-E02`, `CONNECT-TO LANE2`, ESCAPE, `SYSTEM` CR, CR, `LOGOUT` CR, read as
  raw console bytes. TAD 768.

Frame layout as `xmsg-remote-hdlc-2026-12-06.md`: address, control | SINTRAN header (`21 13`, subtype,
destination node, source node, Flags1, length word, checksum) | sub-header (`21 00`, frame flags, role,
destination system, destination port word, source system, source port word, XMCSM) | body | FCS.
Node 100 = `00 64`, node 901 = `03 85`; the TAD's port word was `04 19`, libxmsg's `00 BB`.

## 1. Every frame on the line, from the LOGOUT key to the end

Times are seconds from the start of the run; bytes as they crossed (hex), each frame between `7E`
flags. In the frames below no `7D` escape falls inside a header or a body (one falls in an FCS: `7D 5D`).

```
53.016 901->100  89 CE | 21 13 000E 0064 0385 000A 0108 D9E3 | 21 00 96 84 0064 0419 0385 00BB 0108 |
                 00 00 00 09 01 07 CC CF 47 CF 55 D4 8D | 3B 57                      letter A
53.116 100->901  09 0C | 21 13 0003 0385 0064 000A 0001 DAF5 | 3F 64                      14-byte ACK of Flags1 000A
53.116 100->901  89 0E | 21 13 000E 0385 0064 000B 0108 D9E2 | 21 00 96 00 0385 00BB 0064 0419 0108 |
                 00 00 00 27 01 22 0D 0A 20 30 39 2E 33 34 2E 34 37 20 20 20 20 20 31 36 20 44 45 43
                 45 4D 42 45 52 20 20 20 31 39 38 38 0E 01 00 | 6D 5D                 letter 1
53.116 901->100  09 E1 03 85 | 0D AF                                                    short frame
53.116 901->100  09 01 03 85 | AC A6                                                    short frame
53.116 901->100  09 00 | 21 13 0003 0064 0385 000B 0001 DAF4 | BD DC                      ACK of 000B
53.116 901->100  09 02 | 21 13 000E 0064 0385 000B 0108 D9E2 | 21 00 96 94 0064 0419 0385 00BB 0108 |
                 00 00 00 02 21 00 | 23 7D 5D (= 23 7D)                                letter B
53.217 100->901  09 40 | 21 13 0003 0385 0064 000B 0001 DAF4 | 8B 9C                      ACK of 000B
53.217 100->901  89 42 | 21 13 000E 0385 0064 000C 0108 D9E1 | 21 00 96 00 0385 00BB 0064 0419 0108 |
                 00 00 00 0D 00 04 03 00 00 00 00 03 01 00 0E 01 00 | 3B CA             letter 2
53.217 901->100  09 21 03 85 | 97 A5                                                    short frame
53.217 901->100  09 41 03 85 | DA A0                                                    short frame
53.217 901->100  09 44 | 21 13 0003 0064 0385 000C 0001 DAF3 | D5 2B                      ACK of 000C
53.217 901->100  09 46 | 21 13 000E 0064 0385 000C 0108 D9E1 | 21 00 96 94 0064 0419 0385 00BB 0108 |
                 00 00 00 02 21 00 | 61 5B                                             letter C
53.317 100->901  09 84 | 21 13 0003 0385 0064 000C 0001 DAF3 | 96 54                      ACK of 000C
53.318 901->100  09 61 03 85 | E1 A3                                                    short frame
53.418 100->901  09 86 | 21 13 000E 0385 0064 000D 0108 D9E0 | 21 00 96 00 0385 00BB 0064 0419 0108 |
                 00 00 00 12 01 0C 0D 0A 2D 2D 45 58 49 54 2D 2D 0D 0A 13 02 00 0B | 02 D0   letter 3
53.418 100->901  89 88 | 21 13 000E 0385 0064 000E 0108 D9DF | 21 00 96 00 0385 00BB 0064 0419 0108 |
                 00 00 00 03 0E 01 01 | A6 6B                                          letter 4
53.418 901->100  09 81 03 85 | 40 AA                                                    short frame
53.418 901->100  09 88 | 21 13 0003 0064 0385 000D 0001 DAF2 | 14 EC                      ACK of 000D
53.418 901->100  09 8A | 21 13 000E 0064 0385 000D 0108 D9E0 | 21 00 96 94 0064 0419 0385 00BB 0108 |
                 00 00 00 02 18 00 | 75 AE                                             letter D
53.418 901->100  09 A1 03 85 | 7B A9                                                    short frame
53.418 901->100  09 AC | 21 13 0003 0064 0385 000E 0001 DAF1 | 23 A6                      ACK of 000E
53.519 100->901  07 EA | 21 13 0003 0385 0064 000D 0001 DAF2 | 38 1D                      ACK of 000D
53.519 100->901  09 E1 00 64 | E2 73                                                    short frame
53.519 901->100  09 C1 03 85 | 36 AC                                                    short frame
53.519 901->100  09 CE | 21 13 000E 0064 0385 000E 0008 DADF | 21 00 82 94 0064 0419 0385 00BB 0008 |
                 00 00 00 02 09 00 | 6B EC                                             letter E
53.619 100->901  09 0C | 21 13 0003 0385 0064 000E 0001 DAF1 | 0B 0F                      ACK of 000E
53.620 901->100  09 E1 03 85 | 0D AF                                                    short frame
```

The short frames (address 09, a control byte, then a node number, then FCS) and the address byte 89
against 09 are link-level and are not decoded here: NOT VALIDATED. The ACK frames repeat the Flags1 of
the letter they answer in their own Flags1 field, as in the earlier captures.

## 2. The letters, byte by byte

Body = `00 00`, a length word (bytes after it), then messages `type count bytes`; a lone `00` is fill.

| Letter | From | Body after the head | Meaning |
|---|---|---|---|
| A | libxmsg | `01 07 CC CF 47 CF 55 D4 8D` | 7BDAT, 7 bytes: `LOGOUT` CR with even parity in bit 7 (libxmsg's choice) |
| 1 | SINTRAN | `01 22` + 34 bytes, `0E 01 00` | 7BDAT 34 bytes: `0D 0A`, then ` 09.34.47     16 DECEMBER   1988` (32 bytes: space, `09.34.47`, five spaces, `16`, space, `DECEMBER`, three spaces, `1988`), **no CR LF after the date**; then 7CESC `00`. Length word 0027h = 2 + 34 + 3 |
| B | libxmsg | `21 00` | 7CERS |
| 2 | SINTRAN | `00 04 03 00 00 00 00 03 01 00 0E 01 00` | fill; 7BMMX `00 0000`; fill; 7ECKM `00`; 7CESC `00` |
| C | libxmsg | `21 00` | 7CERS |
| 3 | SINTRAN | `01 0C 0D 0A 2D 2D 45 58 49 54 2D 2D 0D 0A 13 02 00 0B` | 7BDAT 12 bytes CR LF `--EXIT--` CR LF; 7SYCN `000B`; nothing ends the letter (no 7RFI, no 7CESC) |
| 4 | SINTRAN | `0E 01 01` | 7CESC `01` alone, in the same 0.1 s as letter 3 |
| D | libxmsg | `18 00` | 7DUMM (libxmsg answers the 7CESC 01 so) |
| E | libxmsg | `09 00` | 7DCON, frame flags 82, length words 0008: libxmsg hangs up after 7SYCN 000B |

So the 34 bytes of the first letter are CR LF and the date line, with the date's digits and spacing as
the console's date line (`log-in-out-2026-12-02.md`); the date gets no CR LF of its own - the next
text that follows on the screen starts with the CR LF of letter 3. Nothing came back to 7DCON.

What the telnet client got (libxmsg's console): `LOGOUT` CR LF ` 09.34.47     16 DECEMBER   1988` CR LF
`--EXIT--` CR LF CR LF `<session closed>` CR LF. The first `LOGOUT` CR LF is libxmsg's local echo.

## 3. What SINTRAN's CONNECT-TO shows (run 2)

Raw console bytes of terminal 1 from `LOGOUT` on (Python repr; CR = `\r`, LF = `\n`):

```
'LOGOUT\r\n 09.34.47     16 DECEMBER   1988\r\n--EXIT--\r\n(Allowed idle time: 1 minute) \r\n'
```

then, after about 45 s, PROMAN error lines of the machine (`Nucleus not started`, FATAL `Error in Nucleus
initialisation`, `Server stopped` - not part of this question), and 60 s after the log-out:

```
'\r\n\r\n-- CONNECTION TIMEOUT --\r\nTo ensure that the TADs are available to active users, \r\n
a TAD not logged in cannot be held for more than 1 minute.\r\n\r\n\r\n-- DISCONNECTED FROM: LANE2 -- \r\n
Returning to: LANE2 , as user: SYSTEM\r\n@'
```

(line breaks inside the quotes added here). **CONNECT-TO shows the date line at LOGOUT.** The text in
`tad-login-lane2-2026-12-07.md` section 2 (`R@LOGOUT` then `--EXIT--`) left it out; that transcript also
has no empty lines where the wire shows CR LF CR LF, so it was not a byte copy of the screen. Both
`(Allowed idle time: ...)` lines end in a space before CR LF.

## 4. Answers

1. The 34 bytes hold CR LF and the date line ` hh.mm.ss     dd MONTH   yyyy` (32 bytes with DECEMBER), no
   CR LF after it. This is what ndmonlib already sent (`src/support/mon_command.c` `mon_command_logout`);
   ndmonlib's test `tad_driver` now compares this letter with these bytes.
2. The screen at LOGOUT, over libxmsg and over SINTRAN's CONNECT-TO alike: `LOGOUT`, the date line,
   `--EXIT--`. There is no "only --EXIT--" on lane 2.
3. Not measured here: the date line in another month (the length changes with the month name), a
   LOGOUT with a parameter, LOGOUT while a program runs.
