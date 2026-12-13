# XSDRN taking a name away, and the XMSG privilege check (lane 2, 2026-12-13)

Lane 2 is SINTRAN III L07 on the nd100x emulator (no real ND hardware). Probes in
`tools/image/nd100-probes`, command files in `tools/image/lane2-commands`. Runs made with
`tools/image/lane2-commands.sh` and the guest MON trace (`ND100X_GUEST_MON_TRACE=1`).

## 1. Without XFPRV (probe MONZL, commands DRN1)

MONZL is a background program of user SYSTEM. It opens a port and sends to XROUT, with no XFPRV:
XSDRN "LANEB" (no parameter 2), XSGIN "LANEB", XSDRN "LANEB" again, XSGNI from key 0. LANEB had been given
by XMSG-COMMAND (`DEFINE-REMOTE-NAME,,LANEB,200`) before.

- Both XSDRN letters were answered `00 0A 00 00`: status 10, XRPRV, "Caller was not privileged"
  (XMSG-PL-VALUES-L.INCL line 256). The name stayed: afterwards XMSG-COMMAND's
  `DEFINE-REMOTE-NAME,,LANEB,200` printed "Another port already has this name".
- The MON trace shows XROUT itself giving MON 200B with T=000026 (XFM2P) at P=020224, B=000240, for the
  sender's magic number, before it reads a parameter. For MONZL's port it answered T 1.

## 2. After XFPRV (probe MONZM, commands DRN2)

MONZM gives XFPRV with A = -1 first, then on its port: XSDRN with no parameter, XSDRN "NOSUCH",
XSDRN "LANEB", XSGIN "LANEB", XSDRN "LANEB" again.

| Letter | Answer status |
|---|---|
| XSDRN, no parameter | 6 |
| XSDRN "NOSUCH" | 2 (XRUNN) |
| XSDRN "LANEB" | 0 |
| XSGIN "LANEB" | 2 |
| XSDRN "LANEB" again | 2 |

XROUT's XFM2P of MONZM's port answered T 2. Afterwards XMSG-COMMAND's `DEFINE-REMOTE-NAME,,LANEB,200`
printed Ok: the name was really gone. This state had no link, no route and no friend system.

## 3. What the carve says (NDInsight XSGNI page, section 5)

XSDRN's handler calls 020156 at 005707 before any parameter: it asks XFM2P of a local sender and
goes on only with T 2; any other T answers XRPRV 10. A defined name is unlinked and freed by 021216 when
routine 015226 finds no 76B-word record holding the row's key. B is 000240, so the name list at B-136
is 000102.

## 4. The TAD loop probe (TXLOOP)

The earlier probe (run tl4 in `tad-output-loop-lane2-2026-12-13.md`) printed only X: after each MON 2
(OUTBT) it did not allow for the skip return, so the next instruction was skipped. TXLOOP puts a
`JMP *+1` after each MON 2 and printed X, CR, LF on the wire. "No main entry" at its start is harmless:
MONZL printed it too and ran from START.

Whether SINTRAN waits for the other side's 7DUMM before its next data letter was not settled. In the
capture each data letter from B came about 0.1 s after a 7DUMM from A. A byte relay that holds back one
frame breaks LAPB, so the test needs a peer that speaks TAD itself; not built.

## 5. Resends with two letters waiting (tools/xmsg-peer, scripts r12A, r12B)

Two XMSG-COMMAND programs (console and terminal 2) each gave DEFINE-SYSTEM-ROUTE to 901; the peer as
901 took every LAPB frame and acknowledged no letter.

- Run A2 (no more frames from the peer): both letters left together (64.341 s, Flags1 0000 and 0001)
  and were sent again together at 84.176, 104.107 and 124.040 s, each time in the order first sent.
  Nothing more went on the wire. Both programs printed "Remote system is not accessible" (XERNA).
- Run B (the peer's own 19h FFFF 5 s after the first resend): lane 2 answered 13h at once, sent
  neither letter again, and both programs printed "Remote system is not accessible".

Built in ndmonlib: letters that give up together are all given back with XERNA; one giving up while
another is still on an earlier copy stops by name.

## 6. A letter of a cut line given back (scripts r12C, r12D)

One DEFINE-SYSTEM-ROUTE letter to 901, not acknowledged; the line cut 2 s after it for 5 s, then up again.

- Run C (nothing acknowledged after the line came back, every 19h answered): the letter first at
  66.570 s, then the same letter at 86.478, 106.312 and 126.244 s (19.9 s apart, counted from the first
  send through the cut), with no 19h in front of it, and nothing more. XMSG-COMMAND printed "Remote
  system is not accessible".
- Run D (the peer's own 19h FFFF 5 s after LAPB was up again): lane 2 answered 13h at once, the letter
  was never sent again, and XMSG-COMMAND printed "Remote system is not accessible".

Built in ndmonlib: a letter of a cut line given back ends as a letter on a line that stayed up, in
both cases.

## 7. The line back after the resend time, before the 25 s return (scripts r12E, r12F)

One DEFINE-SYSTEM-ROUTE letter to 901, not acknowledged; the line cut 2 s after it, then up again with
every 19h answered and every letter acknowledged. `lane2-innak.sh` now notes the wall time as soon as
the console text is seen (`seen at`, looked at every 0.1 s); the peer's START line gives its wall time.
Runs E2 and F2, peer times:

- Run E2 (cut 20 s): the letter at 78.833; the line given back at 100.863, TCP connected 101.072,
  lane 2's SABM 101.226, LAPB up 101.232. "Remote system is not accessible" was seen at 101.224 (wall
  1797157574.794, peer start 1797157473.570): it came as the line returned, 22.4 s after the letter, after
  the letter's resend time (19.9 s) had passed during the cut. The letter was never sent again and no 19h
  was sent (120 s watched). LIST-SYSTEMS at the end: 901 State 3.
- Run F2 (cut 30 s): the letter at 79.840; the error seen at 104.811, 24.97 s after the letter, during the
  cut (line back at 111.869). The 25 s return of a cut letter, now with a lower bound: 24.87-24.97 s.
- Run E (the same as E2, before the `seen at` note): no resend after the line came back; the error before
  the `answered at` note, which comes 1-2 s after the text.

Built in ndmonlib: a letter of the cut older than its resend time when the line comes back goes back to
its sender with XERNA at once and is not sent again (one letter measured; more stop by name).

## 8. Run G: a second letter 10 s after the first, neither acknowledged

lane2-innak.sh with `TWO="DEFINE-SYSTEM-ROUTE 901,903,100;DEFINE-SYSTEM-ROUTE 901,904,100" TWO_GAP=10`,
peer script `tools/xmsg-peer/scripts/r13G.txt` (answers the 19h with 13h, never acknowledges a letter).
Times are the peer's, in seconds from its start.

| Time | Frame | Note |
|---|---|---|
| 78.702 | 19h F1 FFFF | reachability request; peer answers 13h |
| 78.820 | 0Eh F1 0000 | first letter (console) |
| 88.639 | 0Eh F1 0001 | second letter (terminal 2), 9.8 s later |
| 98.670 | 0Eh F1 0000, 0Eh F1 0001 | both resent together; the second 10.0 s after its first send |
| 118.616 | the same two | |
| 138.511 | the same two | |

Nothing more went on the wire up to 288.6. Both terminals printed "Error in communicating with XROUT." and
"XMSG Kernel error: Remote system is not accessible". The exact time each program got its error back was
not logged. LIST-SYSTEMS afterwards showed 901 in the table.

What it shows: the resend of a letter takes every other letter waiting on the link with it, at their own
Flags1, the earlier letter first. Both letters had four copies and gave up together. Built in ndmonlib
306320c (test part 17 in test_xmsg_net.c).
