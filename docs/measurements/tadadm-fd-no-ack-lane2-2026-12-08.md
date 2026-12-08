# TADADM's FD to another system when the other side never answers (lane 2, 2026-12-08)

For ndmonlib BUGS M79 and sintranx BUGS S63. `tadadm-fd-xfwtf-lane2-2026-12-08.md` found that the FD's XFSND
121014B (XFWTF + XFSEC + XFHIP) returns 1 ms after the other system's acknowledgement datagram. This run
measures what happens when nothing comes back. Measured by Claude for the owner on lane 2; no real ND hardware.

## Setup

`CUT_A_AFTER_FD=1 tools/image/lane2-two-tadadm.sh WORKDIR COS-CONN-TO-E02.PROG 300`: A = system 100 LANEA,
B = system 200 LANEB, linked through the logging TCP relay; CONNECT-TO from A into B, log in as SYSTEM,
WHO-IS-ON, 300 s idle, LOGOUT, 120 s. `COS-CONN-TO-E02:PROG` md5 `e97354d9...`, the same as the earlier runs.

With `CUT_A_AFTER_FD=1` the relay passes everything until the first TCP read B>A that holds TADADM's FD letter
`00 00 00 02 FD 00`; from then on every read A>B is logged (tag `A>B-CUT`) and NOT passed on. So B hears
nothing more from A: not the XMSG acknowledgement datagram and not the HDLC (LAPB) acknowledgements either.
This is a dead line from B's side, not "only the XMSG acknowledgement lost". Dropping only the
acknowledgement datagram was not tried: inside a working LAPB link a dropped I-frame is sent again by LAPB, so
it would arrive late, not never.

Host times below are seconds; all stamps are 1796756xxx.xxx, the last three digits and the fraction shown.

## 1. B's trace (guest MON trace, host time on each line)

| time | what |
|---|---|
| 006.591 | TADADM's walk: XFM2P (T 26B, L=115045), XFGET 6 (L=115153), XFSCM, XFWHD, then XFSND T=121014B (L=115201) |
| 011.519 | the XFSND returns: `A=161616 D=002553 T=000001 X=000011` - status T 1, the same as a send that was acknowledged |
| 011.584 | TADADM's next XFRCV (T 040015B, L=114021) and HOLD 3 s (MON 104B, L=114760), as after an acknowledged FD |
| 011.584-416.571 | HOLDs every 3.000 s to the end of the run; no further XFSND 121014B and no XFM2P (T 26B) from TADADM |

- The send returned 4.928 s after the call, with T = 1. TADADM went on with its HOLD loop at once.
- After this FD, TADADM made no FD and no XFM2P for the rest of the run (405 s, more than 7 rounds of 57 s).
  Which of the walk's checks dropped the TAD (the table word at 110425B+X, the routine 110006B, or the TAD
  being freed) was not read: NOT MEASURED.

## 2. The wire (relay log)

| time | direction | frame |
|---|---|---|
| 006.668 | B>A | the FD: I-frame `7e 09 00 21 13 00 0e 00 64 00 c8 00 0c 00 06 dd a0 21 00 82 54 ...  00 00 00 02 fd 00 ..` (XMSG sequence 0Ch, role 54h) |
| 006.768 | A>B-CUT | A's acknowledgement datagram `21 13 00 03 00 c8 00 64 00 0c 00 01` (dropped) |
| 007.569, 008.571, 009.572, 010.574 | B>A | the same I-frame, byte for byte (same N(S) 0, same XMSG sequence 0Ch): sent again 4 times, 1.0 s apart |
| 011.575 | B>A | `7e 01 3f 00 c8 48 66 7e`: SABM with P (control 3Fh), address 01 |
| 012.577 ... 416.546 | B>A | the same SABM every 1.0 s, to the end of the run (406 of them) |

- The repeats are the HDLC link's own (the I-frame repeated as it was), 5 sends in all at 1.0 s; then the link
  is reset with SABM, once a second, without end. No new XMSG sequence number appeared: XMSG did not send the FD
  again as a new datagram (compare `xmsg-repeat-resend-2026-12-07.md`, where the link stayed up).
- The XFSND returned at 011.519, 0.945 s after the 5th send (010.574) and 0.056 s before the first SABM
  (011.575): it returned when the link gave up on the frame, with T = 1.

## 3. A's side

A's CONNECT-TO kept running. At LOGOUT (typed after the 300 s) A printed
`SYSTEM MALFUNCTION: (See supervisor / MAINLOOP : 5)` / `Network inaccessible, xmsg error:` /
`Unable to deliver message to TAD` / `-- DISCONNECTED FROM: LANEB --` and returned to `C-T:`.

## What this gives a model

- The FD's XFSND to another system does not wait for ever: with a dead line it returned after the link's
  retries ran out (5 sends, 1.0 s apart; 4.93 s after the call), with T = 1, not an error status.
- TADADM then goes on with its HOLDs and does not poll that TAD again (cause not read).
- The link layer goes on to SABM every 1.0 s.

## Still open

- The cause of the TAD leaving the walk (section 1).
- Only the XMSG acknowledgement missing while the link stays up: not measured (see Setup).
