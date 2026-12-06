# XMSG to another system over HDLC on lane 2, second slice (2026-12-06)

The follow-up to `xmsg-remote-hdlc-2026-12-06.md`, using the same setup and the same frame layout (see
that file). Lane 2: SINTRAN III VSX/500 L, XMSG kernel and XMSG-COMMAND 210373M (Release M), on nd100x
b22426d, a private copy of `ND5000.IMG`, `[controller.hdlc.1]` mode client, 127.0.0.1:5841, guest MON
trace on (`ND100X_GUEST_MON_TRACE`). The other end: a throw-away capture program built on libxmsg
(ndmonlib `external/libxmsg`, 1db3a8b). It answered as **system 901**, held one open port with port word
**00BB**, rejected closed ports with XEIMA, had no Flags1 store, logged every TCP read and write in hex,
and sent datagrams on command. Lane 2 is system 100. Two boots. Run by Claude for the owner; no real ND
hardware. Probes `tools/image/nd100-probes/MONYR.MAC` and `MONYS.MAC` (the MONYQ interpreter), real
FMAC-1408D, no diagnostic. Probe rows are octal; frame bytes are hex.

Setup on each boot, in XMSG-COMMAND: `DEF-REMOTE,,D901 901`, `START-LINK,1360,,,-1,,`,
`DEFINE-FRIEND-SYSTEM` `D901`.

## 1. XSDSY: the command DEFINE-SYSTEM-ROUTE

XMSG-COMMAND's `DEFINE-SYSTEM-ROUTE` asks `XROUT system?`, `System?`, `Via system?`. The first answer
says WHICH XROUT gets the letter.

| Answers | Letter (XMSG-COMMAND's XFWRI) | Sent with | Reply |
|---|---|---|---|
| 100, 902, 901 | `01 4A 00 08 01 02 03 86 02 02 03 85`: 4Ah = 74 XSDSY; 1 = system 902, 2 = via 901 | XFSND T 023014B (XFRRO + XFROU + XFSEC), A 144B (100), D 0, X 7 | `01 00 00 00` (XRSOK); nothing on the line |
| 901, 903, 100 | `01 4A 00 08 01 02 03 87 02 02 00 64`: system 903, via 100 | XFSND T 023014B, A 1605B (901), D 0 | from 901, see below; XMSG-COMMAND printed `Ok` |

With XROUT system 100, the local XROUT read the letter and answered `01 00 00 00` with XFSND T 004014B
(XFFWD), A -1, D -1, X 1.

With XROUT system 901, SINTRAN first sent a reachability request **of its own**, then the letter:

```
100 -> 901  09 00 21 13 00 19 03 85 00 64 FF FF 00 01 DA E9                       request 19h, Flags1 FFFF
901 -> 100  09 20 21 13 00 13 00 64 03 85 FF FF 00 01 DA EF                       reply 13h
100 -> 901  09 22 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5  21 00 82 C4 03 85 00 00 00 64 03 B3 01 00
            01 4A 00 08 01 02 03 87 02 02 00 64
```

The frame flags are 82 and the role is C4. XMCSM and the header length word are **0100h**, not the body
length (12). The local XROUT took no part: the letter went straight from XMSG-COMMAND's port 03B3.
The capture node answered with
`09 44 21 13 00 0E 00 64 03 85 00 00 01 00 D9 F5  21 00 86 60 00 64 03 B3 03 85 00 BB 01 00  01 00 00 00`.
This frame's source port was 00BB (the capture program put its session port there; a real XROUT would
use 0000, which is NOT MEASURED). SINTRAN acknowledged it. XMSG-COMMAND's XFRCV gave T 2 (XMROU),
A 024273B, X 4, and the bytes `01 00 00 00`.

## 2. A letter from 901 for a name a lane-2 program holds (MONYR, boot 1)

MONYR: XFOPN P1 = 7, XFP2M gives 100:1741B (03E1h), then XSNAM `*PRBQ` (`53 42 00 08 FF 05 "*PRBQ" 00`,
XFSND 2014B), answered XRSOK (`Z N 021741 161610 000002 000004`, bytes `051400`).

Frame sent by 901 (an XSLET letter to the local XROUT, port 0):

```
09 22 21 13 00 0E 00 64 03 85 00 02 00 0E DA E5  21 00 82 00 00 64 00 00 03 85 00 BB 00 0E
01 41 00 08 FF 05 2A 50 52 42 51 00 48 49          XSLET, -1 "*PRBQ", body "HI"
```

The probe got:

```
^ N 024273 161610 000002 000016    XFRCV+XFWTF P1: T 2 (XMROU), A hashed 901:00BB, X 14 bytes
_ N 001605 000273 000002 000016    XFMST -1: A D = 901:00BB (the SENDER), T 2, X 14
` N 000330 000016 000001 000000    XFREA: 000501 000010 177405 025120 051102 050400 044111 (as sent)
```

**The local XROUT took part.** The trace shows XROUT's XFREA of the 14 bytes, then **XFSND T 105014B**
(XFWTF + XFFWD + XFSEC), A 144B (100), D 1741B (the holder's port), X 1 (its own port).

A second letter sent in SINTRAN's own shape (86/E4, with `-2 D100`):
`... 00 14 DA DE  21 00 86 E4 00 64 00 00 03 85 00 BB 00 14  01 41 00 0E FF 05 "*PRBQ" 00 FE 04 "D100" "HI"`.
It reached the holder the same way: `b N 024273 161610 000002 000024`, `c N 001605 000273 000002 000024`.
The 20 bytes were unchanged, with `-2 D100` still in them. XROUT forwarded it with the same T 105014B.

A letter with a broken name field (`01 41 00 08 0F F0 52 A5 ...`, by mistake) came back from 100. The
returned frame was `21 00 86 60 03 85 00 BB 03 85 00 BB 00 0E` with body `01 06 00 08 ...`: both address
fields are the sender, and byte 1 (the service) is replaced by 06. What status 6 means is NOT MEASURED.

## 3. Messages from 901 to the probe's port: the role byte decides T (MONYR, boot 1)

Every frame went 901:00BB -> 100:03E1, with a 6-byte body:

| Frame flags / role / XMCSM sent | XFRCV (A D T X) | XFMST (A D T X) | Bytes |
|---|---|---|---|
| 82 / E4 / 0006 | 024273 161610 000002 000006 | 001605 000273 000002 000006 | `RCVE40` |
| 82 / 10 / 0006 | 024273 161610 000003 000006 | 001605 000273 000003 000006 | `RCV010` |
| 82 / 94 / 0006 | 024273 161610 000003 000006 | 001605 000273 000003 000006 | `RCV094` |
| 82 / 00 / 0400 (length word 0400 too) | 024273 161610 000001 000006 | 001605 000273 000001 000006 | `RCVX04` |
| 82 / 00 / 0006 | 024273 161610 000001 000006 | 001605 000273 000001 000006 | `RCV060` |

These went straight to the port; the local XROUT made no call. Together with the first slice (00, 84:
T 1):

- role bit 10h gives T 3 (with or without 84h);
- role E4h gives T 2 (XMROU). Which of its bits (40h, 20h) does this is NOT MEASURED;
- 84h gives T 1;
- XMCSM 0400h with a 6-byte body still gives X 6: X is the body length, not XMCSM.

## 4. A non-secure XFSND to a closed port on 901 (MONYR F)

`F N 000001 000443 000001 000007`. The frame was
`... 00 01 00 06 DA EE  21 00 82 00 03 85 01 23 00 64 03 E1 00 06 "NSCLOS"`. The capture node answered with
an RR and the error frame `09 86 21 13 00 07 00 64 03 85 00 01 FF ED DB 0D` (XEIMA, Flags1 0001), and no
ACK. **The sender saw nothing:** the call returned normally, and none of the nine receives that followed
brought it back. Each receive was matched to a frame 901 sent or to the XSNAM answer.

## 5. Reachability

- Boot 2: the link was up at 56.8 s, and the line stayed idle up to 691 s (634 s, more than 10 minutes).
  SINTRAN sent nothing in that time and no reachability request. Only the capture node sent one RR, at
  86 s.
- Both boots: the first time SINTRAN had a datagram for 901 (boot 1 the XSDSY letter, boot 2 MONYS's
  first XFSND), it **sent a reachability request first** (`21 13 00 19 03 85 00 64 FF FF 00 01 DA E9`).
  After the reply 13h, the data followed at Flags1 0000. So no datagram with a body crossed before a
  reachability exchange, and that exchange was started by SINTRAN itself. In the first slice's first boot
  nothing crossed and no request was seen. Why that boot differs is NOT MEASURED.

## 6. Role bytes of a program's XFSND (MONYR boot 1, MONYS boot 2)

Every send is from the probe's P1 (100:03E1 or 03FA), after XFSCM. The XFSNDs to a port go to 901:00BB.

| T | Result | Frame flags / role | XMCSM / length word | Destination |
|---|---|---|---|---|
| 000014B (none), to 901:0123 | T 1 | 82 / 00 | 0006 | 901:0123 |
| 004014B XFFWD alone | **T 177773 (-5)**, A 1605 D 273; nothing sent | - | - | - |
| 022014B XFROU + XFRRO, A 1605 D 0, the XSLET letter | T 1 | **82 / 00** | 000E (body) | 901:0000, source the program |
| 000414B XFTCM | T 1 | 82 / 00 | 0006 | 901:00BB |
| 010014B XFBNC | T 1 | 82 / **08** | 0006 | 901:00BB |
| 100014B XFWTF | T 1 | 82 / 00 | 0006 | 901:00BB |
| 040014B XFWAK | T 1 | 82 / 00 | 0006 | 901:00BB |
| 002014B XFROU alone, letter `-1 *PRBQ -2 D901` | T 1 | **86 / E4** (the local XROUT forwards, T 005014B, A 1605 D 0 X 1) | 0014 (body) | 901:0000, source the program |
| 023014B XFROU + XFRRO + XFSEC, A 1605 D 0, the same letter | T 1 | **82 / 80** | 0014 (body) | 901:0000 |

From the first slice: XFSEC 84, XFHIP 10, XFSEC + XFHIP 94.

- XFBNC gives role bit 08h. XFTCM, XFWTF and XFWAK give no role bit.
- XFROU + XFRRO from a program goes straight to the other system's XROUT, without the local XROUT.
  Without XFSEC the role is 00; with XFSEC it is **80, not 84**.
- The same T 023014B from **XMSG-COMMAND** (section 1) gave **C4**, with XMCSM 0100h. The probe gave 80
  with XMCSM = body length. Both are background programs on the same machine. The visible difference: the
  probe did XFSCM before XFSND, and XMSG-COMMAND sent the element it had just written, with no XFSCM.
  What makes 40h and 04h appear here is NOT MEASURED.
- 86/E4 is seen only on the local XROUT's forward (T 005014B). So far 20h has only appeared together
  with XFFWD in XROUT's calls; that it comes from XFFWD is NOT MEASURED.

## 7. CONNECT-TO toward 901: NOT MEASURED

`CONNECT-TO D901` answered `NO SUCH FILE NAME`. This pack has no CONNECT-TO program (`ndtool -t`: only
`(SYSTEM)COS-TADADM:BPUN` matches CONN/TAD/REMOTE), so the XMCSM of a TAD connect letter could not be
seen. Evidence that does bear on the question: on this machine, **XMCSM is not always the body length**.
XMSG-COMMAND's XSDSY letter carried 0100h in both XMCSM and the header length word (12-byte body), while
the program's letters and messages carried the body length. The real D100 -> D102 capture's 0400h on the
*TADADM letter (libxmsg `extras/tests/vectors/tad_connect_d100_d102.h`, Flags1 00F8, and also 00F9, a
data frame with role 84) fits a value set by the sending program. That this is the cause is NOT MEASURED.

## Still open

- Which T bit or program state gives role bits 40h, 20h and 04h on an XFROU letter (C4 from XMSG-COMMAND,
  80 from the probe, E4 from XROUT's forward).
- What status 06 in a returned letter means.
- The XMCSM a TAD connect letter carries on lane 2 (needs a pack with CONNECT-TO).
- A real machine's XROUT reply frame (source port, flags) to an XSDSY from another system.
- Why the first slice's first boot sent nothing and no reachability request.
