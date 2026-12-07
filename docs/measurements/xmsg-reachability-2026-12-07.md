# XMSG over HDLC: when SINTRAN sends the reachability request (2026-12-07)

Question (RetroServer session, RetroIO `src/BUGS.md`, Q group): when does SINTRAN send the reachability
request (subtype 19h)? Measured on lane 2: SINTRAN III VSX/500 L, XMSG kernel and XMSG-COMMAND 210373M
(Release M), nd100x 143f68a, a private copy of `ND5000.IMG`, `[controller.hdlc.1]` mode client,
127.0.0.1:5843. The other end: a throw-away capture program as **system 901**, on libxmsg (ndmonlib
`external/libxmsg` 1db3a8b: LAPB, byte framing, SINTRAN header and checksum) with the XMSG layer written
by hand so every Flags1 could be chosen. It was not built into any repository. It ACKed every data frame,
answered a letter to its XROUT (port 0) with `01 00 00 00`, and answered a 19h with a 13h only when told
to. Lane 2 is system 100. Four boots of lane 2 while the capture program kept running (nd100x closes TCP
when it stops, so the LAPB link is new on every boot; the capture program kept its XMSG counter). Run by
Claude for the owner; no real ND hardware. Frame layout as in `xmsg-remote-hdlc-2026-12-06.md`; bytes
are hex, times are seconds since the capture program started (wall clock).

Setup on each boot, in XMSG-COMMAND: `DEF-REMOTE,,D901 901`, `START-LINK,1360,,,-1,,`,
`DEFINE-FRIEND-SYSTEM` `D901`. Lane 2 originated datagrams with `DEFINE-SYSTEM-ROUTE` 901, 903, 100 (an
XSDSY letter to 901's XROUT). 901 originated an XSGIN letter for `D901` to lane 2's XROUT (port 0):
body `01 52 00 06 FF 04 44 39 30 31`.

## 1. Two different 19h frames

| Frame from lane 2 | When |
|---|---|
| `21 13 00 19 03 85 00 64 FF FF 00 01 DA E9` - Flags1 FFFF | lane 2 has a datagram to send and has not exchanged reachability with 901 since it booted |
| `21 13 00 19 03 85 00 64 nn nn 00 01 ..` - Flags1 = the Flags1 of the data frame just received | a data frame from 901 arrives and lane 2 has not exchanged reachability with 901 since it booted; the data frame is dropped (no ACK, not delivered) |

No 19h was sent at link start: not after START-LINK on any boot, not after a SABM from 901 (section 4).

## 2. Lane 2 rebooted, 901 sends first at an old count (boot 2)

901's counter stood at 0002 from boot 1. 901 did not answer the 19h at first.

```
 74.482 901->100  09 00 21 13 00 0E 00 64 03 85 00 02 00 0A DA E9 21 00 82 00 00 64 00 00 03 85 00 BB 00 0A 01 52 00 06 FF 04 44 39 30 31
 74.582 100->901  09 20 21 13 00 19 03 85 00 64 00 02 00 01 DA E7       19h, Flags1 0002 (echo); no ACK
114.744 901->100  (the same frame again, Flags1 0002)
114.844 100->901  09 42 21 13 00 19 03 85 00 64 00 02 00 01 DA E7       19h again; no ACK
125.838 901->100  09 44 21 13 00 13 00 64 03 85 00 02 00 01 DA ED       901 sends reply 13h, Flags1 0002
128.839 901->100  (the frame again, Flags1 0002)
128.940 100->901  09 84 21 13 00 07 03 85 00 64 00 02 FF DE DB 1B       error 07, FFDE = -34 XENSE
139.990 901->100  09 68 21 13 00 0E 00 64 03 85 00 00 00 0A DA EB ...   the frame at Flags1 0000
140.091 100->901  09 A6 21 13 00 03 03 85 00 64 00 00 00 01 DA FF       ACK 0000
140.091 100->901  09 A8 21 13 00 0E 03 85 00 64 00 00 00 0A DA EB 21 00 86 60 03 85 00 BB 03 85 00 BB 00 0A 01 00 00 04 02 02 03 85
                                                                        XROUT's answer (D901 = 901), lane 2's Flags1 0000
```

- Before 901's first datagram lane 2 sent nothing but LAPB (SABM, UA, RR).
- After it: the echo 19h, nothing else, and no repeat of its own in 40 s.
- After the 13h, lane 2 expects **0000** from 901 (0002 got XENSE, 0000 was taken), and lane 2's own
  first datagram to 901 carries **0000**. Lane 2 never sent a 19h with FFFF on this boot.
- Boot 1 (both sides new, 901 at 0000) gave the same: the first frame at 0000 got `19h` Flags1 0000
  and no ACK; after 901's 13h (Flags1 0000) the same frame at 0000 was ACKed and answered.

## 3. Lane 2 rebooted, lane 2 sends first (boot 3)

901's counter stood at 0002.

```
329.573 100->901  09 00 21 13 00 19 03 85 00 64 FF FF 00 01 DA E9       19h, Flags1 FFFF
329.574 901->100  09 20 21 13 00 13 00 64 03 85 FF FF 00 01 DA EF       13h
329.674 100->901  09 22 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5 21 00 82 C4 03 85 00 00 00 64 03 C7 01 00 01 4A 00 08 01 02 03 87 02 02 00 64
                                                                        the XSDSY letter, Flags1 0000
329.674 901->100  ACK 0000, then the answer at Flags1 0002
329.774 100->901  09 64 21 13 00 07 03 85 00 64 00 02 FF DE DB 1B       XENSE
342.241 901->100  the answer again at Flags1 0000
342.341 100->901  09 86 21 13 00 03 03 85 00 64 00 00 00 01 DA FF       ACK 0000; XMSG-COMMAND printed Ok
```

Boot 4 gave the same with 901 at 0003 (572.342 to 572.542), after an echo-19h period in which 901's
13h was held back: lane 2's 19h FFFF did not wait for the echo request to be answered.

## 4. 901 restarts (loses its counters) while lane 2 keeps running (boot 2)

Before: both directions had passed 0000.

1. 901 sent SABM (`01 3F 03 85`); lane 2 answered with its own SABM, UA, RR. No 19h.
2. Lane 2 sent the XSDSY letter at **Flags1 0001** (175.335), no 19h first: lane 2 does not start a
   reachability request because the link was restarted.
3. 901 answered at **0000** (an old count): lane 2 sent an LAPB RR only - no ACK, no 19h, no error, and
   the answer was not delivered (XMSG-COMMAND kept waiting; nothing more in 30 s).
4. 901 sent the request `21 13 00 19 00 64 03 85 FF FF 00 01 DA E9` (215.636); lane 2 answered
   `21 13 00 13 03 85 00 64 FF FF 00 01 DA EF`.
5. 901 sent the answer at 0000: ACK 0000, XMSG-COMMAND printed `Ok`.
6. Lane 2's next datagram (242.370) carried **0000**, not 0002: the exchange zeroed both directions.

## 5. The echo 19h is held back for about 20 s (boot 4)

With 901 not answering the 19h, the same data frame was sent again and again. Echo 19h seen at 413.4,
437.9, 467.8, 516.6, 537.6. Frames 2, 4, 6, 8, 14 and 17.9 s after an echo 19h got nothing at all (no
ACK, no 19h; only an LAPB RR); frames 21.0, 24.4, 29.9 and 48.8 s after one got a new 19h. So: at most one echo
19h per period of 18 to 21 s. Whether the period is a fixed timer, and its exact length, is NOT
MEASURED.

## Rule (from these runs)

- Lane 2 keeps "reachability exchanged with system N" per boot. Until it has it:
  - its first datagram to N is preceded by a 19h with Flags1 FFFF; after the 13h it sends at 0000;
  - a data frame from N is dropped and answered with a 19h carrying that frame's Flags1 (at most one per
    about 20 s); after N's 13h it expects 0000 from N.
- Any completed exchange (either side's request, any Flags1 in the 13h) zeroes both counters on lane 2.
- A link restart (SABM, new TCP) does not clear this state and starts nothing.
- When N restarted and sends at an old (lower) count, lane 2 drops the frame silently; when N sends at a
  higher count than expected, lane 2 answers XENSE (07, FFDE). So a restarted node must send the request
  19h FFFF itself; lane 2 will not ask.

Side note: lane 2's XROUT answer to 901's XSGIN letter (section 2, 140.091) carries 901:00BB as both
destination and source, as the returned letter in `xmsg-remote-hdlc-2-2026-12-06.md` section 2 did.

## Still open

- The exact length of the echo-19h hold-back, and whether it runs on emulated or wall-clock time.
- Whether a 13h whose Flags1 does not match the echo 19h is checked (boot 2 answered 0002 to a 0002
  echo; a mismatching value was not tried): NOT MEASURED.
- A frame at a count lower than expected after a completed exchange, other than 0000 after 0001: NOT
  MEASURED.
- Whether a real D100 behaves the same (all of this is lane 2 on nd100x): NOT MEASURED.
