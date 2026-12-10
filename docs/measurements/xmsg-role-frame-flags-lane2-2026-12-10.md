# XMSG role byte 40h/54h and frame flags: what sets them (lane 2, 2026-12-10)

For sintranx PLAN G11 and ndmonlib BUGS.md M79 ("The role byte (40h/54h/94h) and frame flags
(82h/86h/92h/96h) ... not built"). Measured by Claude for the owner on lane 2; no real ND hardware.

## Setup

- Two lane-2 machines, the set-up of `tools/image/lane2-two-tadadm.sh` (A = system 100 LANEA, HDLC
  client; B = system 200 LANEB, HDLC server; a TCP relay between them that logs every read in hex with
  the host time). SINTRAN III VSX/500 L, XMSG kernel and XMSG-COMMAND 210373M, nd100x ebe56ff, each on
  its own copy of `ND5000.IMG` (md5 `7fa5fbba0c90...`, the original only read). Guest MON trace on.
  XMSG-COMMAND on both: `DEFINE-LOCAL-SYSTEM`, `DEFINE-REMOTE-NAME`, `START-LINK,1360,,,-1,,`,
  `DEFINE-FRIEND-SYSTEM`, then `START-TADADM` on both, as in the script.
- Changed from the script for this run: the ND-500 swapper was not started (the probe is an ND-100
  program; with it, START-SWAPPER answered `Other user(s) already logged on ND-500(0)` on A and hung on
  B), and instead of CONNECT-TO the probe below was put on A and run as user SYSTEM (a background
  program). Private ports 20301 (B) and 20302 (relay).
- Probe MONYT (`tools/image/nd100-probes/MONYT.MAC`; the MONYS interpreter, `tools/image/nd100-probes/MONYS.MAC`, with a new case table),
  built with the real FMAC-1408D and BRF-LINKER-C01 by `tools/image/lane2-nd100.sh`. Every case is one
  MON 200B; the console row is the case letter, then A D T X after the call, in octal. Case A is XFOPN, the last (l) XFDCT. Groups of four
  cases: XFGET n, XFWRI the body, XFSCM, XFSND. Bodies: to B's XROUT (port word 0) the 4 bytes
  `00 45 00 00`; to port word 04D5 on B the 6 bytes `00 00 00 02 46 31`. Port word 04D5 was TADADM's
  port on B in an earlier run; in this run B answered every message to it with an error frame
  (below), so it was not an open port. That does not change the bytes A sent.
- The relay log was decoded byte by byte: split at `7E`, `7D` escapes undone, FCS dropped. Every frame
  of the probe's run is below, in order; only the link-level start-up frames (`01 3F`, `01 73`,
  `09 01`) before it are left out.

## The probe's cases and what A sent

| Group | Cases | XFGET | XFPRV in force | XFSND T, A, D | XFSND returned T | Frame: flags / role | XMCSM |
|---|---|---|---|---|---|---|---|
| G1 | B-E | 6 | none | 022014B (XFROU+XFRRO), 310B (200), 0 | 1 | 82 / **00** | 0006 |
| G2 | F-I | 400B | none | 022014B | 1 | 82 / **00** | 0100 |
| G3 | J-M | 2000B | none | 022014B | 1 | 82 / **00** | 0400 |
| - | N | | XFPRV (T 36B) A 177777B: T 1 | | | | |
| G4 | O-R | 6 | -1 | 022014B | 1 | 82 / **40** | 0006 |
| G5 | S-V | 6 | -1 | 023014B (+XFSEC) | 1 | 82 / **C4** | 0006 |
| G6 | W-Z | 6 | -1 | 000014B, 310B, 2325B (04D5) | 1 | 82 / **40** | 0006 |
| G7 | [ to ^ | 6 | -1 | 121014B (XFWTF+XFSEC+XFHIP), 310B, 2325B | 177755B | 82 / **54** | 0006 |
| - | _ | | XFPRV A 0: T 1 | | | | |
| G8 | grave accent to c | 6 | 0 | 000014B, 310B, 2325B | 1 | 82 / **00** | 0006 |
| G9 | d-g | 6 | 0 | 121014B, 310B, 2325B | 177755B | 82 / **14** | 0006 |
| G10 | h-k | 6 | 0 | 021014B (XFSEC+XFHIP), 310B, 2325B | 1 | 82 / **94** | 0006 |

Every frame, relay time (s), direction, address + control | SINTRAN header | sub-header | body:

```
779.325 A>B 09 00 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6                     reachability request (A's own)
779.426 B>A 09 20 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac                     reply
779.526 A>B 09 22 | 21 13 00 0e 00 c8 00 64 00 00 00 06 dd ac | 21 00 82 00 00 c8 00 00 00 64 05 27 00 06 | 00 45 00 00   G1
779.526 A>B 09 24 | 21 13 00 0e 00 c8 00 64 00 01 01 00 dc b1 | 21 00 82 00 00 c8 00 00 00 64 05 27 01 00 | 00 45 00 00   G2
779.526 A>B 09 26 | 21 13 00 0e 00 c8 00 64 00 02 04 00 d9 b0 | 21 00 82 00 00 c8 00 00 00 64 05 27 04 00 | 00 45 00 00   G3
779.526 A>B 09 28 | 21 13 00 0e 00 c8 00 64 00 03 00 06 dd a9 | 21 00 82 40 00 c8 00 00 00 64 05 27 00 06 | 00 45 00 00   G4
779.627 B>A 03 a2 21 13 00 03 00 64 00 c8 00 00 00 01 dd bc                     ACK 0000
779.627 B>A 09 a4 21 13 00 03 00 64 00 c8 00 01 00 01 dd bb                     ACK 0001
779.627 B>A 09 a6 21 13 00 03 00 64 00 c8 00 02 00 02 dd b9                     ACK 0002
779.627 B>A 09 a8 21 13 00 03 00 64 00 c8 00 03 00 03 dd b7                     ACK 0003
779.727 A>B 07 4a | 21 13 00 0e 00 c8 00 64 00 04 00 06 dd a8 | 21 00 82 c4 00 c8 00 00 00 64 05 27 00 06 | 00 45 00 00   G5
779.727 A>B 03 ac | 21 13 00 0e 00 c8 00 64 00 05 00 06 dd a7 | 21 00 82 40 00 c8 04 d5 00 64 05 27 00 06 | 00 00 00 02 46 31   G6
779.727 A>B 09 ae | 21 13 00 0e 00 c8 00 64 00 06 00 06 dd a6 | 21 00 82 54 00 c8 04 d5 00 64 05 27 00 06 | 00 00 00 02 46 31   G7
779.827 B>A 05 0a | 21 13 00 0e 00 64 00 c8 00 00 00 06 dd ac | 21 00 86 60 00 64 05 27 00 64 05 27 00 06 | 00 08 00 00
779.827 B>A 09 0c | 21 13 00 0e 00 64 00 c8 00 01 01 00 dc b1 | 21 00 86 60 00 64 05 27 00 64 05 27 01 00 | 00 00 00 0e 01 04 00 c8 00 01 fe 05 4c 41 4e 45 42 00
779.827 B>A 09 0e | 21 13 00 0e 00 64 00 c8 00 02 04 00 d9 b0 | 21 00 86 60 00 64 05 27 00 64 05 27 04 00 | 00 00 00 0e 01 04 00 c8 00 01 fe 05 4c 41 4e 45 42 00
779.827 B>A 09 00 | 21 13 00 0e 00 64 00 c8 00 03 00 06 dd a9 | 21 00 86 60 00 64 05 27 00 64 05 27 00 06 | 00 08 00 00
779.928 A>B 03 20 21 13 00 03 00 c8 00 64 00 00 00 01 dd bc                     ACK 0000
779.928 A>B 09 22 21 13 00 03 00 c8 00 64 00 01 00 02 dd ba
779.928 A>B 09 24 21 13 00 03 00 c8 00 64 00 02 00 03 dd b8
779.928 A>B 09 26 21 13 00 03 00 c8 00 64 00 03 00 04 dd b6
780.028 B>A 07 22 21 13 00 03 00 64 00 c8 00 04 00 01 dd b8                     ACK 0004
780.028 B>A 03 84 21 13 00 07 00 64 00 c8 00 05 ff ed dd c6                     subtype 07, 0005, FFEDh
780.028 B>A 09 86 21 13 00 07 00 64 00 c8 00 06 ff ed dd c5                     subtype 07, 0006, FFEDh
780.028 B>A 09 88 | 21 13 00 0e 00 64 00 c8 00 04 00 06 dd a8 | 21 00 86 60 00 64 05 27 00 64 05 27 00 06 | 00 08 00 00
780.128 A>B 09 a8 21 13 00 03 00 c8 00 64 00 04 00 05 dd b4
780.128 A>B 09 aa | 21 13 00 0e 00 c8 00 64 00 07 00 06 dd a5 | 21 00 82 00 00 c8 04 d5 00 64 05 27 00 06 | 00 00 00 02 46 31   G8
780.128 A>B 09 ac | 21 13 00 0e 00 c8 00 64 00 08 00 06 dd a4 | 21 00 82 14 00 c8 04 d5 00 64 05 27 00 06 | 00 00 00 02 46 31   G9
780.228 B>A 09 ea 21 13 00 07 00 64 00 c8 00 07 ff ed dd c4
780.228 B>A 09 ec 21 13 00 07 00 64 00 c8 00 08 ff ed dd c3
780.329 A>B 09 e1 00 64
780.329 A>B 09 ee | 21 13 00 0e 00 c8 00 64 00 09 00 06 dd a3 | 21 00 82 94 00 c8 04 d5 00 64 05 27 00 06 | 00 00 00 02 46 31   G10
780.429 B>A 09 0e 21 13 00 07 00 64 00 c8 00 09 ff ed dd c2
780.529 A>B 09 01 00 64
```

(Relay times shortened: 1796903 seconds dropped.)

## What sets the role byte - measured

1. **40h is XFPRV.** The same program, the same XFSND (022014B, or 000014B), gives role 00h before
   XFPRV, 40h after XFPRV with A -1, and 00h again after XFPRV with A 0 (G1/G4, G6/G8). It does not
   depend on the T of that XFSND, on the destination (XROUT or a port) or on the buffer size.
   - The carve agrees and says where: MFSND (segment 076 S3XMK, 125507B-125513B) sets bit 6 (40h) of
     the word at B+135B when bit 6 of word 1 of the record at B+65B is set; MFPRV (126646B, symbol
     `MFPRV` in XMSG-SYMBOL-LIST) clears that bit for A = 0 (126653B `BSET ZRO 60 DT`, stored at
     126701B through `LDX ,B 65`) and sets it otherwise (126664B `BSET ONE 60 DT`). Read, not run;
     the check MFPRV makes before setting the bit (126665B-126676B) was not decoded.
   - TADADM's first call is XFPRV A -1 (`xmsg-rt-xfprv-xfwak-2026-12-06.md`; seen again in this run's
     trace of A: `T=000036 A=177777`, T 1). That is why its plain XFSND T 000014B went out as role 40h in
     `connect-to-remote-lane2-2026-12-08.md` frame 3/7. XROUT's frames with 40h (E4h, 60h) are the same
     bit; that XROUT itself calls XFPRV was not checked in its trace here.
2. **54h** = XFPRV (40h) + XFHIP (10h) + XFSEC (04h), with XFWTF set: G7, T 121014B, the T TADADM's FD
   uses. Without XFPRV the same T gives **14h** (G9).
3. **80h** = XFSEC without XFWTF, as M79 already reads from YSEND: 023014B with XFPRV gives **C4h** (G5),
   021014B without gives **94h** (G10); 121014B (XFWTF) gives no 80h either way (G7, G9).
4. **XFRRO/XFROU** add nothing to the role (G1 00h, G4 40h). XFHIP is the same T bit (13) as XFRRO;
   with XFROU it did not give 10h (G4), without XFROU it did (G7, G9, G10).
5. So, measured: role = (XFPRV in force ? 40h : 0) + (T bit 13 and not XFROU ? 10h : 0) + (XFSEC ?
   04h : 0) + (XFSEC and not XFWTF ? 80h : 0), plus the 08h (XFBNC) and 20h (XFFWD) of the earlier
   files, which were not varied here. Combinations of XFPRV with XFBNC and XFFWD were not measured.

## Frame flags - what this run shows, and what it does not

- Every frame A's probe sent was **82h**: buffer 6, 256 and 1024 bytes alike (G1-G3, XMCSM 0006, 0100,
  0400), with and without XFPRV, XFSEC, XFWTF, XFHIP. So 86h is **not** set by the buffer size, by
  XFPRV or by any of those T bits from a fresh XFGET buffer.
- Every message B's XROUT sent back was **86h / 60h**, destination and source both the probe's port
  (0527), in the probe's own buffer size (XMCSM 0006, 0100, 0400 echoed): the letter `00 45 00 00`
  answered `00 08 00 00` in a 6-byte buffer and `00 00 00 0E 01 04 00 C8 00 01 FE 05 "LANEB" 00`
  (B's system number and name) in the 256- and 1024-byte ones.
- **GUESS, NOT VALIDATED:** 04h of the frame flags (86h against 82h) is set when a program sends back a
  message it received from the other system (the same buffer), not a fresh XFGET buffer. It fits
  every frame here and in `connect-to-remote-lane2-2026-12-08.md` (XROUT's forward and returns,
  TADADM's answers in CONNECT-TO's 0400 buffer, CONNECT-TO's sends at XMCSM 0400 = 86h; 7DCON and FD
  from fresh 8- and 6-byte buffers = 82h). The test was tried and did not run: probe MONYU (`tools/image/nd100-probes/MONYU.MAC`; A XFOPN,
  send the letter to B's XROUT, XFRCV with XFWTF, XFSND the received message to B) - its XFRCV
  (T 100013B) returned at once with T 1, A 0 before B's return had arrived, so the received-message
  send never happened (its XFSND gave T 177752B). Next step: the same probe with a wait (MON 104B or
  XFRCV with the wait the real programs use) between the send and the XFRCV.
- **10h of the frame flags (92h/96h)** came only from B's TAD (the TAD driver inside SINTRAN) and from
  CONNECT-TO's sends to the TAD in the earlier file; no probe can send from a TAD port. NOT MEASURED.

## Other things this run showed

- B answered each message to port word 04D5 (not open on B in this run) with a short frame, subtype
  **07**, the message's Flags1 number, and the word **FFEDh** (-19, XEIMA in the libxmsg naming), in
  place of an ACK (Flags1 0005-0009). XFSND with XFWTF returned T **177755B** (-19) on A (G7, G9);
  without XFWTF it returned T 1 (G6, G8, G10).
- A started the link's traffic with its own reachability request (Flags1 FFFF) before the first
  message, as in `xmsg-remote-hdlc-2-2026-12-06.md`.

## Still open (M79 items not settled here)

- Frame flags 04h and 10h (above).
- TADADM's FCh/FDh buffer size and the -21 on CONNECT-TO's XFWRI, and where the receiving SINTRAN puts
  a message from another system (M79): not touched by this run.
