# XMSG: a message across a cut line and after it comes back (lane 2, 2026-12-12)

Question (sintranx PLAN G2): what does SINTRAN do when the line between two systems is cut while a
program wants to reach the other system, and when the line comes back? The idle case is in
`xmsg-link-drop-idle-lane2-2026-12-12.md` (no frame and no console line at all).

**Answer.** During the cut, CONNECT-TO said `UNSUCCESSFUL CONNECT:` / `Remote system LANEB not available`.
When the line came back, **both** systems sent SABM by themselves, about 1 s after the TCP connection,
and the link was up again with no START-LINK typed. Both consoles printed
`** XROUT: Link restarted, LUN 1360B **`. A CONNECT-TO 64 s after the return went through: 19h FFFF, 13h,
the letter at 0000, `=== CONNECTION ESTABLISHED ===`.

Round 3 gave the same two console results; its run was not written up. This page is the rerun.

## Setup

Two lane-2 SINTRANs (SINTRAN III VSX/500 L, nd100x checkout at 2351d3f, private copies of `ND5000.IMG`):
A = system 100 LANEA, B = system 200 LANEB (`--set-cpu 200`). B's HDLC line listens on a TCP port; A
connects through a relay that logs every TCP read with the host time, and that can cut the line (both
sockets closed, A's reconnects refused) and give it back. Run by Claude with
`MSG=1 tools/image/lane2-drop.sh /tmp/xm4/drop 180 180`, which:
- on both: `SET-AVAILABLE`; in XMSG-COMMAND `DEFINE-LOCAL-SYSTEM`, `DEFINE-REMOTE-NAME` for itself,
  `START-LINK,1360,,,-1,,`, then `DEFINE-REMOTE-NAME` for the other, `DEFINE-FRIEND-SYSTEM` the other,
  `LIST-SYSTEMS`, `EXIT`; then `START-TADADM`;
- puts `(SYSTEM)COS-CONN-TO-E02:PROG` on both packs;
- 60 s into the cut: on A `COS-CONN-TO-E02`, `CONNECT-TO LANEB`, then `EXIT` at `C-T:`;
- 60 s after the line came back: on B `COS-CONN-TO-E02`, `CONNECT-TO LANEA`.

The run folder (`/tmp/xm4/drop` on the Linux disk: A.txt, B.txt, relay.log, t-* time files) was not kept.
Times below are host seconds (Unix time) from relay.log and the t-* files. No real ND hardware.

## Times

| Event | Host time |
|---|---|
| A-B TCP connected, link started | 1797091062.711 |
| Last frames before the cut (LAPB start: UA, RR both ways) | 1797091149.629 - .933 |
| Cut: both sockets closed | 1797091243.782 |
| A: `CONNECT-TO LANEB` typed | 1797091310.356 |
| Line given back; A-B TCP connected | 1797091467.720 |
| B: `CONNECT-TO LANEA` typed | 1797091534.211 |

Between the cut and the return, A's nd100x tried to reconnect about once a second (222 refusals in the
relay log). That is nd100x's TCP client, not SINTRAN.

## 1. CONNECT-TO during the cut (A)

```
C-T: CONNECT-TO LANEB


UNSUCCESSFUL CONNECT:
Remote system LANEB not available
C-T:
1988.12.16 09:38:01 ** XROUT: Link restarted, LUN 1360B **

EXIT

@
```
No frame could go (the line was cut). The `Link restarted` line came on A's console during the cut,
between the 60 s and 90 s marks. Which event in A made it is not known from this run: the relay
refused every connection then, so it was not the line coming back.

## 2. The line comes back

Every byte the relay passed, in order (HDLC frames with flags and FCS, address 01 = command, 09 = I/RR):
```
1797091467.720 CONNECTED A-B
1797091468.723 A>B 7e 01 3f 00 64 2e 09 7e     SABM (P), info 0064 = 100
1797091468.823 B>A 7e 01 3f 00 c8 48 66 7e     SABM (P), info 00C8 = 200
1797091468.924 A>B 7e 01 73 00 64 fb aa 7e     UA
1797091469.024 B>A 7e 01 73 00 c8 9d c5 7e     UA
1797091469.125 A>B 7e 09 01 00 64 43 7a 7e     RR
1797091469.225 B>A 7e 09 01 00 c8 25 15 7e     RR
```
The same six frames, byte for byte, as at the first link start before the cut (1797091149). Nobody typed
START-LINK again. B printed `1988.12.16 09:40:34 ** XROUT: Link restarted, LUN 1360B **` (between its
30 s and 60 s marks after the return; the guest clock cannot be mapped to host time from this run).

## 3. CONNECT-TO after the return (B)

```
1797091534.430 B>A 7e 09 00 21 13 00 19 00 64 00 c8 ff ff 00 01 dd a6 ea aa 7e                19h FFFF
1797091534.531 A>B 7e 09 20 21 13 00 13 00 c8 00 64 ff ff 00 01 dd ac 24 78 7e                13h FFFF
1797091534.631 B>A 7e 89 22 21 13 00 0e 00 64 00 c8 00 00 04 00 d9 b2 21 00 86 e4 00 64 00 00 00 c8 05 4e
                   04 00 00 41 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 41 45 65 7e
                                                                   the letter -1 *TADADM, -2 LANEA, Flags1 0000
1797091534.732 A>B ... 03 ACK 0000, then 0E Flags1 0000: TADADM's answer 00 41 00 08 01 02 00 00 02 02 00 0a
```
then the TAD open and its answer, as in `connect-to-remote-lane2-2026-12-08.md`. B's console:
```
C-T: CONNECT-TO LANEA

=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 768
```
(the TAD then timed out after its idle minute: `-- CONNECTION TIMEOUT --`).

No datagram had crossed between A and B before the cut, so this run does not show whether a cut clears the
reachability exchange. The 19h FFFF here may just be B's first datagram to A.

## Not measured

- A message on the link, or waiting for it, at the moment of the cut.
- What made A's `Link restarted` line during the cut.
- A system that never ran START-LINK when the line comes back (both had run it here).

## Used by

ndmonlib `mon_xmsg_net_link_lost` / `mon_xmsg_net_link_back` (src/net/mon_xmsg_net.c), test
`test_line_cut_and_back` in test/unit/test_xmsg_net.c; sintranx PLAN G2.
