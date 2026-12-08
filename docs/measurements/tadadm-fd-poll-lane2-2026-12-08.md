# TADADM's FD message to a TAD on another system: timing over a 7-minute connection (2026-12-08)

For ndmonlib BUGS M79 (sintranx PLAN Phase 2, "TADADM's FD poll to a TAD on another system"). Measured by
Claude for the owner on lane 2; no real ND hardware.

## Setup

As `connect-to-remote-lane2-2026-12-08.md` (two lane-2 SINTRAN III VSX/500 L machines on nd100x, A = system 100
LANEA with `COS-CONN-TO-E02:PROG` md5 `e97354d9...`, B = system 200 LANEB made with `ndtool --set-cpu 200`, the
same XMSG-COMMAND lines, `START-TADADM` on both, guest MON trace on both), with these differences:

- nd100x at `~/repos/nd100x/build/bin/nd100x` as on 2026-12-08; pack md5 `7fa5fbba...` copied for each machine.
- A logging TCP relay 5894 -> 5893 that wrote each TCP read with the host time; frames split at `7E`, `7D`
  escapes undone, FCS dropped. Times below are seconds from the moment `COS-CONN-TO-E02` was typed on A.
- The run on A: `CONNECT-TO LANEB`, ESCAPE, `SYSTEM` + blank password, `WHO-IS-ON`, then **240 s with no key**,
  `LOGOUT`, then **150 s with no key**, then one RETURN and 70 s more.

## 1. The frames (XMSG acknowledgements `21 13 00 03 ...` and link frames left out)

```
  1.981 A>B 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6                     subtype 19h, Flags1 FFFF
  2.082 B>A 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac                     subtype 13h, Flags1 FFFF
  2.182 A>B 86/E4  200:0000 <- 100:0540  the *TADADM letter (as the earlier file, frame 1)
  2.283 B>A 86/40  100:0540 <- 200:04EB  `00 41 00 08 01 02 00 00 02 02 00 0A`
  2.383 A>B 86/84  the 13-byte TAD open
  2.483 B>A 86/40  the 28-byte answer, naming the TAD 200:0540
  2.483 B>A 92/00  from the TAD: `18 00` (7DUMM)
  ...   (ESCAPE, log-in, WHO-IS-ON: the same messages as the earlier file)
 11.101 B>A 96/00  the WHO-IS-ON text, ending `R@`
 50.461 B>A 82/54  100:0540 <- 200:04EB  XMCSM 0006  `00 00 00 02 FD 00`
107.649 B>A 82/54  the same FD
164.840 B>A 82/54  the same FD
222.035 B>A 82/54  the same FD
253.088 A>B 96/84  `LOGOUT` CR
253.690 B>A 96/00  CR LF `--EXIT--` CR LF ..., then `0E 01 01` (7CESC)
253.790 A>B 96/94  `18 00`, `21 00`
279.131 B>A 82/54  the same FD
315.191 A>B 82/94  200:0540 <- 100:0540  `00 00 00 02 09 00` (7DCON), A printed CONNECTION TIMEOUT
(nothing more but link frames up to the end of the run, about 475 s)
```

(Port 0540 on A is CONNECT-TO; on B 0540 is the TAD and 04EB TADADM's port, as the 28-byte answer names them.)

## 2. What the timing shows

- **Interval**: FD to FD 57.188, 57.191, 57.195, 57.096 s (host time). SINTRAN's own clock ran with the host
  clock in this run: the remote banner said 09.35.42 at 4.688 s and LOGOUT printed 09.39.50 at 253.188 s,
  248 s against 248.5 s.
- **Not tied to the connection's start**: the first FD came 47.98 s after TADADM's 28-byte answer (2.483 s).
  In the earlier run it came 11.9 s after it (`connect-to-remote-lane2-2026-12-08.md`, 854.456 -> 866.379).
  So the first FD is not a fixed time after the TAD opens; a timer that runs on its own and sends FD to every
  connected partner at its tick would give both, but that is NOT MEASURED (one partner only, two runs).
- **Not tied to traffic**: the FD at 50.461 came 39.4 s after the last TAD data (11.101); the FDs kept their
  57.19 s step with no key typed for 240 s.
- **After LOGOUT**: one more FD came (279.131, still on the 57.1 s step from 222.035), while the TAD was logged
  out but still connected. CONNECT-TO ended the connection with 7DCON at 315.191 (61.5 s after `--EXIT--`,
  the 1-minute rule it prints). **No FD came after the 7DCON** (the next tick would have been about 336 s; the
  line was watched to about 475 s).
- **What A answers**: nothing above the XMSG acknowledgement. No message from A follows any FD.
- **Sender**: FD's source is TADADM's port (04EB), role 54h, frame flags 82h, XMCSM 0006, as in the earlier
  files.

## 3. B's guest MON trace (level 1)

- TADADM (P=113357/114762): between messages it arms its port 11B with XFRCV 040015B (XFWAK) and waits in
  MON 104B with T 177777B. Over the whole run the trace has 162 such 104B calls and 208 MON 200B calls at
  P=113357. B's whole trace has 29 XFWRI calls (MON 200B T 7) and none with D 000006; which register carries
  the length was not re-checked in this run. In the quiet stretches between FDs only the 104B loop above and
  the 60 s program below appear, as in the earlier file: no level-1 MON call of TADADM is seen sending FD. Who sends it, and from which timer, is
  NOT MEASURED.
- Another program (P=110435/110210/114427, B register 000324/000277) wakes on a 5670B-unit (60 s SINTRAN time)
  step read with MON 11B (D 051332B -> 057222B -> 065112B) and makes XFRCV calls (T 15B, 040017B). 60 s is not
  the 57.19 s FD step, so this is not taken as the FD timer. What program it is was not looked up.

## 4. The reachability exchange (open item of the earlier file)

Before the first letter, A sent subtype **19h** with Flags1 FFFFh, and B answered with subtype **13h**, Flags1
FFFFh (1.981 and 2.082 s, both 14-byte SINTRAN headers with no sub-header). That is when COS-CONN-TO-E02 was
started, before `CONNECT-TO LANEB` was typed; which call on A caused it was not looked up in A's trace.

## 5. Role 40h/54h and frame flags 92h/96h (sintranx PLAN item 1b)

Not settled by this run. Seen again: 40h on TADADM's two answers, 54h on FD, 92h/96h on the TAD's data. B's TAD
data is sent by SINTRAN's TAD driver, which is not in the level-1 trace, and FD has no level-1 sender either
(section 3), so the guest MON trace cannot show which call or T bits set these. Settling it needs a trace below
level 1 (the XMSG kernel's own send path on B) or reading the XMSG kernel code: NOT MEASURED.

## Still open

- Which part of SINTRAN on B sends FD, and what its timer is (57.19 s measured; the cause not).
- Whether one timer serves all partners (needs two connections at once).
- What sets role 40h, 54h and frame flags 92h/96h.
