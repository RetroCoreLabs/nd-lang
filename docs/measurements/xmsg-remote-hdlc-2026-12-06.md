# XMSG to another system over HDLC on lane 2 (2026-12-06)

Lane 2: SINTRAN III VSX/500 L, XMSG kernel and XMSG-COMMAND 210373M (Release M), on nd100x, a private
copy of `ND5000.IMG`, the machine of `tools/image/lane2-nd100.sh` plus `[controller.hdlc.1]` mode client,
127.0.0.1:5840. The other end of the line was a small capture program built on libxmsg (ndmonlib
`external/libxmsg`, commit 1db3a8b): it listened on 5840, answered the link as **system 901**, held one
open port with port word `00DD`, wrote every TCP read and write in hex, and sent datagrams on command.
With no Flags1 store: its counters started at 0. It was a throw-away tool and is not in any repository.
The guest MON trace was on (`ND100X_GUEST_MON_TRACE`, nd100x 5d283e0): each MON 200B with its
registers, and the bytes of every XFWRI and XFREA. Run by Claude for the owner; no real ND hardware.

The lane-2 machine is **system 100**. Probe `tools/image/nd100-probes/MONYQ.MAC` (the table interpreter
of MONYA), real FMAC-1408D and BRF-LINKER-C01, no diagnostic. Two boots, the same commands; both gave
the same letters. Numbers in probe rows are octal; frame bytes are hex.

Frame layout used below (offsets in the frame between the 7E flags, after unescaping):

```
0 address  1 control  | SINTRAN header (14): 2 "21 13"  4 subtype word  6 dst node  8 src node
10 Flags1  12 length word  14 checksum | sub-header (14): 16 "21 00"  18 frame flags  19 role
20 dst system  22 dst port word  24 src system  26 src port word  28 XMCSM | body | FCS (2)
```

(The offsets in libxmsg's `xmsg_subhdr.h` count from the SINTRAN header, without address and control:
there, frame flags = 16, role = 17, XMCSM = 26.)

## 1. XMSG-COMMAND: the XROUT letters (none crosses the wire)

Every letter below is the XFWRI of XMSG-COMMAND, sent with XFSND T 023014B to the local XROUT; the
reply is XROUT's XFWRI, read back by XMSG-COMMAND. Letter: serial, service, a length word = bytes of
the parameters after it, then parameters (number, byte count, value). Nothing went on the HDLC line for
any of them.

| Command | Letter | Reply |
|---|---|---|
| `DEF-REMOTE,,D901 901` | `01 49 00 0A FF 04 "D901" 02 02 03 85` - 49h = 73 XSDRN; -1 the name, 2 the number 901 | `01 00 00 00` |
| `START-LINK,1360,,,-1,,` | `01 4C 00 0A 01 02 02 F0 04 04 00 00 FF FF` - 4Ch = 76 XSLKI; 1 = LU 2F0h = 1360B; 4 = two words 0, -1 (the empty fields send nothing) | `01 00 00 08 01 02 00 02 02 02 00 01` |
| `DEFINE-FRIEND-SYSTEM`, `System? D901` | first `01 52 00 06 FF 04 "D901"` - 52h = 82 XSGIN | `01 00 00 04 02 02 03 85` (2 = 901) |
| | then `01 58 00 08 01 02 00 01 02 02 03 85` - 58h = 88 XSDAT; 1 = sub-service 1, 2 = system 901 | `01 00 00 08 01 02 00 01 02 02 03 85` |

XSDSY (74) was not sent by any of these commands: **NOT MEASURED**. After the three commands
LIST-SYSTEMS shows 901 with the link address and access `*----F`.

## 2. The link start

After START-LINK, SINTRAN sent SABM; the capture node answered UA and RR; SINTRAN sent UA and RR:

```
100 -> 901   01 3F 00 64            SABM, info = 100
901 -> 100   01 73 03 85            UA, info = 901
901 -> 100   09 01 03 85            RR
100 -> 901   01 73 00 64            UA
100 -> 901   09 01 00 64            RR
```

SINTRAN sent no reachability request of its own. With the link up and no reachability exchange, a probe
run (first boot) put **nothing** on the line: its three XFSEC messages came back at once as XMTRE with
XEIMA (T 4, X 177755B), its non-secure messages and its letter were never seen again (that run's bodies
were empty: its XFGET asked for 0 bytes, so this is one run, and only of this case). After the capture
node sent a reachability request, SINTRAN answered:

```
901 -> 100   09 00  21 13 00 19 00 64 03 85 FF FF 00 01 DA E9   request 19h, Flags1 FFFF
100 -> 901   09 20  21 13 00 13 03 85 00 64 FF FF 00 01 DA EF   reply 13h
```

and the second boot's sends below all went out. Right after the reply, SINTRAN's PROMAN printed
`Nucleus not started` / `Error in Nucleus initialisation` / `Server stopped`, each tagged `D901.901`.

## 3. A program sending to system 901 (MONYQ, second boot)

```
A N 000007 000000 000001 000000    XFOPN: P1 7
B N 000144 001761 000001 000000    XFP2M P1: system 100, port word 1761B = 03F1h
C..F                               XFGET 6, XFWRI "SND000", XFSCM, XFSND 14B     -> F N 000001 000335 000001 000007
G..J                               the same, "SND010", XFSND 1014B (XFSEC)        -> J N 000001 000335 000001 000007
K..N                               "SND200", XFSND 20014B (XFHIP)                 -> N N 000001 000335 000001 000007
O..R                               "SND210", XFSND 21014B (XFSEC+XFHIP)           -> R N 000001 000335 000001 000007
S..V                               the 20-byte XSLET letter, XFSND 2014B (XFROU)  -> V N 000001 000000 000001 000007
W..Z                               "CLOSED", XFSND 1014B to 901:0123 (closed)     -> Z N 000001 000443 000001 000007
```

Each XFSND was A 1605B (901) D the port word, X P1. All answered T 1, A 1, D and X as loaded.

The frames, in the order they crossed (100 -> 901; each answered by an RR and a 14-byte ACK of the same
Flags1 from 901):

```
09 22 21 13 00 0E 03 85 00 64 00 00 00 06 DA EF  21 00 82 00 03 85 00 DD 00 64 03 F1 00 06  "SND000"
09 24 21 13 00 0E 03 85 00 64 00 01 00 06 DA EE  21 00 82 84 03 85 00 DD 00 64 03 F1 00 06  "SND010"
09 66 21 13 00 0E 03 85 00 64 00 02 00 06 DA ED  21 00 82 10 03 85 00 DD 00 64 03 F1 00 06  "SND200"
09 88 21 13 00 0E 03 85 00 64 00 03 00 06 DA EC  21 00 82 94 03 85 00 DD 00 64 03 F1 00 06  "SND210"
09 AA 21 13 00 0E 03 85 00 64 00 04 00 06 DA EB  21 00 82 84 03 85 01 23 00 64 03 F1 00 06  "CLOSED"
09 CC 21 13 00 0E 03 85 00 64 00 05 00 14 DA DC  21 00 86 E4 03 85 00 00 00 64 03 F1 00 14
                                                 01 41 00 0E FF 05 "*PRBQ" 00 FE 04 "D901" "HI"
```

| What the program did | Frame flags | Role | XMCSM | Destination | Source |
|---|---|---|---|---|---|
| XFSND, no option | 82 | 00 | body length | 901:00DD | 100:03F1 |
| XFSND + XFSEC | 82 | 84 | body length | 901:00DD | 100:03F1 |
| XFSND + XFHIP | 82 | 10 | body length | 901:00DD | 100:03F1 |
| XFSND + XFSEC + XFHIP | 82 | 94 | body length | 901:00DD | 100:03F1 |
| XFSND + XFROU, XSLET to `-1 *PRBQ -2 D901` | 86 | E4 | body length (0014h) | 901:0000 | 100:03F1 (the program, not XROUT) |

- The length word of the SINTRAN header (offset 12) is the body length too.
- XMCSM is the body length also on the letter: 0014h, not a class word 0400h.
- The letter body crossed unchanged, `-2 D901` still in it. The local XROUT read the letter (its XFREA,
  20 bytes) and sent it on with **XFSND T 005014B** (XFFWD 4000B + XFSEC 1000B + XFSND), A 1605B, D 0,
  X its own port 1: a forward, which is why the frame carries the program's port as source. So the letter
  left after the CLOSED message although the program sent it first.
- Rule for frame-flag bit 04h from these frames: 86 on the message XROUT forwarded, 82 on every message a
  program sent itself. Only one forwarded message was seen.
- Role bits as seen: 80h+04h with XFSEC, 10h with XFHIP, both together 94h; E4h on XROUT's forward
  (XFFWD + XFSEC). Which T bit makes 40h+20h is NOT MEASURED (only that one forward was seen).

## 4. A secure message to a closed port on the other side

The capture node answered the CLOSED frame with an RR and an XMSG error frame
`09 CA 21 13 00 07 00 64 03 85 00 04 FF ED DB 0A` (subtype 07, Flags1 0004, code FFEDh = -19 XEIMA) and
no ACK, as libxmsg does for a closed port (its form, not a real machine's, in this run). The sending
program got the message back on its own port:

```
[ N 024443 161613 000004 177755    XFRCV+XFWTF P1: T 4 (XMTRE), A hashed magic of 901:0123, X -19 (XEIMA)
\ N 001605 000443 000004 000006    XFMST -1: A D = 901:0123 (where it was sent), T 4, X 6 (length)
] N 000330 000006 000001 000000    XFREA 16 bytes: "CLOSED", as sent
```

The same answer as for a closed local port (`xmsg-secure-send-2026-12-05.md`, row R).

## 5. The other way: frames to the probe's port

The capture node sent five frames to 100:03F1 from 901:00DD, body 6 bytes, XMCSM 0006. SINTRAN
acknowledged each (subtype 03, the same Flags1). The probe's XFRCV+XFWTF, XFMST -1 and XFREA gave, for
every one of them:

| Frame flags / role sent | XFRCV (A D T X) | XFMST (A D T X) | Bytes read |
|---|---|---|---|
| 82 / 00 | 024335 161613 000001 000006 | 001605 000335 000001 000006 | `RCV082` |
| 82 / 84 | 024335 161613 000001 000006 | 001605 000335 000001 000006 | `RCV184` |
| 86 / 00 | 024335 161613 000001 000006 | 001605 000335 000001 000006 | `RCV286` |
| 96 / 00 | 024335 161613 000001 000006 | 001605 000335 000001 000006 | `RCV396` |
| 92 / 00 | 024335 161613 000001 000006 | 001605 000335 000001 000006 | `RCV492` |

- T 1 (XMTNO) for all five: the frame flags and role sent made no difference the program could see.
- A of XFRCV is the hashed sender magic (024335B for 901:00DD); XFMST gives the sender's system and port
  word exactly as they stood in the sub-header source fields (901, 00DDh).
- X is the body length.

One frame sent by the capture node, as an example (901 -> 100, Flags1 0000):
`09 EE 21 13 00 0E 00 64 03 85 00 00 00 06 DA EF 21 00 82 00 00 64 03 F1 03 85 00 DD 00 06 "RCV082"`.

## Still open

- XSDSY (74): not sent by DEF-REMOTE, START-LINK or DEFINE-FRIEND-SYSTEM.
- Whether SINTRAN ever starts the reachability exchange itself on HDLC, and whether it needs it before
  sending (one run without it, with empty bodies).
- The role byte for XFROU without forward, XFFWD alone, XFTCM, XFBNC; a second forwarded message.
- A real machine's own XEIMA frame for a closed port (here it came from libxmsg).
- A non-secure message to a closed port on the other side; a letter to a name the other side holds.
- The probe's receives with other role bytes (E4, 10, 94) and with XMCSM other than the body length.
