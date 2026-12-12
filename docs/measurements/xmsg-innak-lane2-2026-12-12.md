# XMSG over HDLC: when does SINTRAN answer a 19h with INNAK (2026-12-12)

Question (RetroIO, via the XMSG/COSMOS lane): when does SINTRAN answer a reachability request 19h with an
INNAK (`21 FE 00 17 .. FFFF FFFD`) instead of a 13h reply? After an INNAK, does it still drop data and send
its own echo 19h, and does a later 19h get a 13h? Is a 13h's Flags1 checked against the echo 19h?

**Answer: no INNAK was seen.** 20 reachability requests from the peer in six boots, in every case listed
below, each got a 13h about 0.1 s later. So nothing here says when SINTRAN sends an INNAK; the cases
tried are the ones where it does NOT. The two follow-up questions about "after an INNAK" could not be
asked.

Setup: lane 2 = SINTRAN III VSX/500 L on nd100x 934625d (ND5000.ini machine, a private copy of
`ND5000.IMG`), `[controller.hdlc.1]` mode client to 127.0.0.1 on a port picked per run. Lane 2 is system
100. The other end is `tools/xmsg-peer/xmsg_peer` (system 901), built from libxmsg 9b82411 (byte framing,
LAPB, SINTRAN header and checksum); the XMSG layer is its script, so every frame is chosen by hand. It
logs every LAPB frame both ways with the time in seconds since it started (monotonic clock). Runs by
`tools/image/lane2-innak.sh WORKDIR SCRIPT full|nofriend`; in XMSG-COMMAND `DEF-REMOTE,,D901 901`, for
`full` also `DEFINE-FRIEND-SYSTEM` `D901` (before `START-LINK` in the boots C, D and E; in boots A and B the
friend question was still open while the script ran, so those two count as "no friend"), then
`START-LINK,1360,,,-1,,`. The letter used is the XSGIN letter for `D901` to lane 2's XROUT (port 0) of
`xmsg-reachability-2026-12-07.md`, only Flags1 changed. Run by Claude for the owner; no real ND hardware.
Bytes are hex.

## 1. Every 19h got a 13h

| Case | Boot, mark | 19h sent (Flags1) | Answer |
|---|---|---|---|
| Right after LAPB came up, nothing queued, no exchange yet, no friend | A C1, nofriend E1 | FFFF | 13h FFFF |
| Right after LAPB came up, friend defined | C F1 | FFFF | 13h FFFF |
| While lane 2's own echo 19h (sent for a dropped letter) was unanswered | A C3 | FFFF | 13h FFFF |
| Soon (5-8 s) after a completed exchange | A C5, B D6, C F5, D G5, E H5 | FFFF | 13h FFFF |
| 2 s after the previous 19h was answered | E H5 | FFFF | 13h FFFF |
| A 19h with Flags1 0003 | E H6 | 0003 | 13h **0003** |
| Peer not a friend system (DEF-REMOTE only) | nofriend E3 | FFFF | 13h FFFF |

Frames, boot E (friend defined):
```
125.480 901->100  09 AC 21 13 00 19 00 64 03 85 FF FF 00 01 DA E9   19h FFFF
125.582 100->901  09 EA 21 13 00 13 03 85 00 64 FF FF 00 01 DA EF   13h FFFF
127.482 901->100  09 CE 21 13 00 19 00 64 03 85 FF FF 00 01 DA E9   19h FFFF again 2 s later
127.587 100->901  09 0C 21 13 00 13 03 85 00 64 FF FF 00 01 DA EF   13h FFFF
135.486 901->100  09 E0 21 13 00 19 00 64 03 85 00 03 00 01 DA E6   19h 0003
135.594 100->901  09 2E 21 13 00 13 03 85 00 64 00 03 00 01 DA EC   13h 0003 (the 19h's Flags1)
```

The 13h carries the Flags1 of the 19h it answers, and Flags2 0001.

Not tried: a 19h while lane 2's own 19h **FFFF** (the one it sends when it has a datagram to send) is
unanswered; the "state 0 / state 4" case (it was not known here which state word that means); a peer with
no DEF-REMOTE at all (the run was lost: the script was replaced on disc while it ran; not repeated).

## 2. A 19h zeroes the count both ways

After every answered 19h, lane 2 took the peer's next letter at **0000** and ACKed it, and its own answer
went out at 0000 too (boot C F5 -> F6, boot D G5 -> G6, boot E H6 -> H7). A letter at 0002 after that got
XENSE (boot D):
```
121.909 901->100  0Eh 0000 (letter)   -> 03h ACK 0000, XROUT answer 0Eh 0000
129.911 901->100  0Eh 0002 (letter)   -> 21 13 00 07 03 85 00 64 00 02 FF DE   error 07, FFDE = -34 XENSE
```
A letter at FFFF after 0000 and 0001 had been taken (boot C F4) got nothing at all: no ACK, no error, no 19h
in 8 s.

## 3. The 13h's Flags1 is not checked

Boot E, friend defined: the first letter at 0000 got the echo 19h (Flags1 0000) and no ACK, as in
`xmsg-reachability-2026-12-07.md`. The peer answered with a 13h whose Flags1 was **0005**, not 0000; the same
letter at 0000 was then ACKed and answered:
```
 99.465 901->100  0Eh 0000 (letter)
 99.574 100->901  09 20 21 13 00 19 03 85 00 64 00 00 00 01 DA E9   echo 19h 0000, no ACK
104.470 901->100  09 22 21 13 00 13 00 64 03 85 00 05 00 01 DA EA   13h 0005
109.471 901->100  0Eh 0000 (letter)
109.575 100->901  03h ACK 0000, then XROUT's answer 0Eh 0000
```
Boot D did the same with a 13h at 0000 (the echo's value): the same result.

## 4. A letter from a system that is not a friend

With DEF-REMOTE but no DEFINE-FRIEND-SYSTEM (boot nofriend, and boots A and B before the friend was
given), every letter got **error 07, Flags2 FFD8 = -40** (XEREJ, "network remote reject", name from libxmsg
`sintran_error_name`), also after a 19h/13h exchange, and no echo 19h except the very first letter of boot B
(echo 19h 0000):
```
 85.238 901->100  0Eh 0000 (letter)
 85.340 100->901  09 42 21 13 00 07 03 85 00 64 00 00 FF D8 DB 23   error 07, FFD8
```
That this is BECAUSE of the missing friend rests on the boots: the same letter was taken in every boot
where the friend was given first (C, D, E). The kernel code that sends it was not read.

## Files

- Peer: `tools/xmsg-peer/xmsg_peer.c`, built by `tools/xmsg-peer/build.sh OUTPUT`.
- Lane-2 run: `tools/image/lane2-innak.sh`.
- Peer scripts: `tools/xmsg-peer/scripts/` (boot A = fullA.txt ... E = fullE.txt, nofriend = plain.txt). The logs
  were on the Linux disk of the run and are not kept.
