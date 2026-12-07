# XMSG over HDLC: repeats, low counts and lane 2's own resends (2026-12-07)

Question (RetroServer session, following `xmsg-reachability-2026-12-07.md`): after a completed
reachability exchange, what does lane 2 do with (1) a repeat of a data frame it already took and ACKed,
(2) a frame whose Flags1 is 2 or more below the expected one; (3) how often and how many times does it
resend its own datagram when no ACK comes, and what does the sending program get; (4) does a resend keep
its Flags1 when a 13h arrives in the middle?

Setup as in `xmsg-reachability-2026-12-07.md`: lane 2 = SINTRAN III VSX/500 L, XMSG-COMMAND 210373M
(Release M), nd100x 07fa191, a private copy of `ND5000.IMG`, `[controller.hdlc.1]` mode client,
127.0.0.1:5851. The other end: a throw-away capture program as **system 901** on libxmsg (ndmonlib
`external/libxmsg` 1db3a8b: byte framing, LAPB, SINTRAN header and checksum), not built into any
repository. Its XMSG layer was written by hand so that it could send any Flags1, withhold ACKs, and
answer every 19h with a 13h at once. Every LAPB frame was logged in hex with the time in seconds since
the capture program started (monotonic clock). XMSG-COMMAND setup on each boot: `DEF-REMOTE,,D901 901`,
`START-LINK,1360,,,-1,,`, `DEFINE-FRIEND-SYSTEM` `D901`. Two boots; on the second the guest MON trace
was on (`ND100X_GUEST_MON_TRACE`). Console text was timed by a poller on the same clock (about 0.25 s
resolution). Run by Claude for the owner; no real ND hardware. Bytes are hex, register values octal.

The frame 901 sent is the XSGIN letter to lane 2's XROUT (port 0) from the reachability write-up, with
only Flags1 (and the checksum) changed:
`21 13 00 0E 00 64 03 85 ff ff 00 0A cc cc 21 00 82 00 00 64 00 00 03 85 00 BB 00 0A 01 52 00 06 FF 04 44 39 30 31`.
Lane 2 answers a taken one with an ACK and an XROUT reply (`01 00 00 04 02 02 03 85`) to 901:00BB.

## 0. The exchange first (boot 1)

```
 63.391 901->100  09 00 21 13 00 19 00 64 03 85 FF FF 00 01 DA E9        19h FFFF
 63.492 100->901  09 20 21 13 00 13 03 85 00 64 FF FF 00 01 DA EF        13h
 66.393 901->100  09 22 21 13 00 0E 00 64 03 85 00 00 00 0A DA EB ...    letter, Flags1 0000
 66.493 100->901  09 42 21 13 00 03 03 85 00 64 00 00 00 01 DA FF        ACK 0000
 66.493 100->901  09 44 21 13 00 0E 03 85 00 64 00 00 00 0A DA EB 21 00 86 60 ...   XROUT reply, Flags1 0000
 66.493 901->100  09 64 21 13 00 03 00 64 03 85 00 00 00 01 DA FF        901 ACKs it
```

## 1. A repeat of a frame already taken

```
 70.394 901->100  09 66 21 13 00 0E 00 64 03 85 00 00 00 0A DA EB ...    the same letter, Flags1 0000 again
 70.495 100->901  09 81 00 64                                            LAPB RR only
 76.396 901->100  09 68 21 13 00 0E 00 64 03 85 00 00 ...                once more
 76.496 100->901  09 A1 00 64                                            LAPB RR only
```

No ACK, no error frame, no 19h, no second XROUT reply, and nothing in the next 44 s. The next letter at
0001 (120.191) was ACKed and answered at once: the repeat changed nothing.

## 2. Low counts, and where "low" turns into "high"

Expected 0003 (after 0001 and 0002 were taken): 0001 (128.194), 0000 (134.196) and FFFE (140.197) each
got an LAPB RR only - dropped silently, as the repeat. 0003 (146.198) was then ACKed and answered.

Then more values, each 4 to 5 s apart; "XENSE" = `21 13 00 07 03 85 00 64 <Flags1> FF DE ..` (error 07,
FFDE = -34), "silent" = LAPB RR only:

| Expected | Sent | (Sent - expected) & 7FFF | Answer |
|---|---|---|---|
| 0004 | 0005 | 0001 | XENSE |
| 0004 | 8003 | 7FFF | silent |
| 0004 | 8004 | 0000 (only bit 15 differs) | silent |
| 0004 | 8005 | 0001 | XENSE |
| 0004 | C000 | 3FFC | XENSE |
| 0005 | 8005 | 0000 (only bit 15 differs) | silent |
| 0005 | 8004 | 7FFF | silent |
| 0005 | 8006 | 0001 | XENSE |
| 0005 | 8003 | 7FFE | silent |
| 0005 | 0006 (twice) | 0001 | XENSE, both times |
| 0006 | 4005 | 3FFF | XENSE |
| 0006 | 4006 | 4000 | silent |
| 0006 | 2006 | 2000 | XENSE |
| 0006 | 6006 | 6000 | silent |
| 0006 | 8006 | 0000 (only bit 15 differs) | silent |
| 0006 | C005 | 3FFF | XENSE |
| 0006 | C006 | 4000 | silent |

At the end of each group (expected 0004, 0005, 0006) the expected value itself was sent and was ACKed and
answered: neither a silent drop nor an XENSE had moved it. Every row is one frame on boot 1.

## 3. Lane 2's own datagram with no ACK

The capture program withheld every ACK; `DEFINE-SYSTEM-ROUTE` 901, 903, 100 made XMSG-COMMAND send an
XSDSY letter to 901's XROUT. Three runs, the same pattern:

| Run | Before it | Sent (Flags1) | Resends | Console "Error in communicating with XROUT. / XMSG Kernel error: Remote system is not accessible" |
|---|---|---|---|---|
| A, boot 1 | exchange done, counts at 0007 | 320.500 (0007) | 340.429, 360.358, 380.287 | printed (time not recorded on this run) |
| C, boot 1 | run B (section 4) | 790.406 (0000) | 810.337, 830.269, 850.099 | 870.15 |
| D, boot 2 | lane 2 just booted | 19h FFFF 1011.785, 13h back, then 1011.885 (0000) | 1031.715, 1051.644, 1071.574 | 1091.56 |

- Gaps between sends: 19.93, 19.93, 19.93 / 19.93, 19.93, 19.83 / 19.83, 19.93, 19.93 s. First send plus
  **3 resends**, about 20 s apart; the program is told about **20 s after the last resend** (79.7 s after the
  first send in runs C and D).
- Every resend is the same bytes (same Flags1, same checksum), each in a new LAPB I-frame.
- At the end nothing goes on the wire: no error frame, no 19h, no DISC or SABM. The link stays up: lane 2
  sent its next datagram on it in the next run without a new SABM.
- After run A, LIST-SYSTEMS showed 901 with State 0 (it was 4 before) and the send sequence at 8 (the
  unACKed 0007 was skipped); receive stayed 7.
- After a give-up, the next datagram is preceded by a 19h FFFF again (run B after A; run E after D):
  giving up clears "reachability exchanged with 901".
- What XMSG-COMMAND got (boot 2, MON trace, run D; run E the same): the letter came back to its port.
  `XFRCV` (MON 200B, T 040015B) returned **T 4 (XMTRE, a returned message), X 177747B = -25 (XERNA, remote
  system not available)**, A 024000B, D 161610B. Its `XFREA` then read 14B (12) bytes: the letter unchanged,
  `01 4A 00 08 01 02 03 87 02 02 00 64`.

Side note: lane 2 never answered the capture program's own LAPB keepalive poll (RR with P=1 after 30 s
idle, e.g. 106.504, 410.306, 1101.590), before or after a give-up. Whether that is nd100x or SINTRAN:
NOT MEASURED.

## 4. A 13h in the middle of the resends

Run B (boot 1) and run E (boot 2), ACKs withheld:

```
660.677 100->901  09 E8 21 13 00 19 03 85 00 64 FF FF 00 01 DA E9        19h FFFF (after run A's give-up)
660.677 901->100  09 AE 21 13 00 13 00 64 03 85 FF FF 00 01 DA EF        13h
660.777 100->901  09 0A 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5 ...    the letter, 0000 - no ACK
680.607 100->901  09 0C 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5 ...    resend, 0000
689.585 901->100  09 E0 21 13 00 19 00 64 03 85 FF FF 00 01 DA E9        901 sends 19h FFFF
689.685 100->901  09 2E 21 13 00 13 03 85 00 64 FF FF 00 01 DA EF        lane 2 answers 13h
689.77  console   Error in communicating with XROUT. / XMSG Kernel error: Remote system is not accessible
```

Run E: 19h/13h 1167.953, letter 1168.053, resend 1187.989, 901's 19h 1195.909, lane 2's 13h 1196.009,
console error 1195.96 (poller resolution), XFRCV T 4 X 177747B as in section 3.

So the resend neither keeps its Flags1 nor takes a new one: **the pending datagram is given up at once**
when the exchange completes, and the program gets it back as XMTRE with XERNA. Nothing more was sent. The
next datagram (run C) carried 0000 and had **no** 19h in front: the exchange of run B counted.

## Rules (lane 2, from these runs)

- Receive, after an exchange, with E = the expected Flags1 and d = (Flags1 - E) & 7FFF:
  - Flags1 = E (all 16 bits): ACK, deliver, E + 1;
  - d = 1 .. 3FFF: error frame 07 with XENSE (FFDE), not delivered, E unchanged;
  - d = 4000 .. 7FFF, or d = 0 with bit 15 different: dropped silently (LAPB RR only), E unchanged.
  So a repeat of the last frame taken (d = 7FFF) is never ACKed again: a sender that missed the ACK
  gets no second one. The exact edges 3FFF / 4000 were each measured once (expected 0006); values in
  between were sampled, not swept.
- Send: first copy plus 3 resends, 19.8 to 19.9 s apart, same bytes. About 20 s after the last resend the
  datagram is returned to the sending port as XMTRE with X = -25 (XERNA); nothing goes on the wire; the
  link stays up; the system's state goes to 0, the send count moves on by one, and the next datagram
  starts with a 19h FFFF.
- A completed exchange (19h from the other side, lane 2's 13h) while a datagram waits for its ACK returns
  that datagram at once the same way (XMTRE, XERNA); it is not resent.

## Still open

- Whether the 20 s period runs on emulated or wall-clock time: NOT MEASURED (nd100x ran at its normal speed).
- Whether a frame from 901 arriving during lane 2's resends (not an ACK) changes them: NOT MEASURED.
- An ACK for an older or newer Flags1 than the one waiting: NOT MEASURED.
- More than one datagram waiting at once (window, order of the returns): NOT MEASURED.
- Whether a real D100 behaves the same (all of this is lane 2 on nd100x); the coordinator's note of about
  40 s between resend sweeps on a real D100 does not match the 20 s here: NOT MEASURED here.
