# TADADM's FD step with a partner on another system: 19 HOLDs, not 20 (2026-12-08)

For ndmonlib BUGS M79. `tadadm-hold-loop-lane2-2026-12-08.md` measured TADADM's HOLD loop alone: 3.000 s per
MON 104B, a round of 20 = 60.0 s. `tadadm-fd-poll-lane2-2026-12-08.md` measured FD to a TAD partner on another
system every 57.19 s. This run measures both at once on B, with host times, to find where the 2.81 s goes.
Measured by Claude for the owner on lane 2; no real ND hardware.

## Setup

`tools/image/lane2-two-tadadm.sh` (kept for a rerun): the two machines of `connect-to-remote-lane2-2026-12-08.md`
(A = system 100 LANEA, B = system 200 LANEB made with `ndtool --set-cpu 200`, each on its own copy of
`ND5000.IMG` md5 `7fa5fbba...` with `(SYSTEM)COS-CONN-TO-E02:PROG` md5 `e97354d9...`), nd100x
`~/repos/nd100x/build/bin/nd100x` of 2026-12-06, the same XMSG-COMMAND lines, `START-TADADM` on both. A logging
TCP relay between A's HDLC client and B's HDLC server writes every TCP read with the host time. Both nd100x run
with `ND100X_GUEST_MON_TRACE=1` and stderr through a line stamper, so every `[GMON ...]` / `[GRET ...]` line has
the host time. On A: `COS-CONN-TO-E02`, `CONNECT-TO LANEB`, ESCAPE, `SYSTEM` + blank password, `WHO-IS-ON`,
240 s with no key, `LOGOUT`, 120 s more. Times below are seconds from the moment `COS-CONN-TO-E02` was typed.

## 1. FD on the wire (B>A, sub-header `21 00 82 54`)

```
48.565  105.661  162.856  220.047  277.148      gaps 57.096  57.195  57.191  57.101
```

The same step as the earlier file (57.19, 57.10 there too).

## 2. TADADM's 104B on B (P=114762B, A=111151B)

126 calls in the trace. Every gap between two calls is 2.984-3.002 s, **except the call right after each FD**,
which is 3.109-3.202 s after the one before it:

```
 45.474  104B
 48.565  FD on the wire
 48.666  104B   (3.192 after 45.474)
 51.654  104B   2.988
 ...            3.000 each
102.654  104B
105.661  FD on the wire
105.763  104B   (3.109 after 102.654)
```

- **No HOLD ends early.** With the partner connected, every HOLD is 3.000 s, as with no partner.
- **Between two FDs there are 19 HOLDs**, not 20: 48.666 ... 102.654 is 19 calls, and the HOLD of 102.654
  ends at 105.654, where the FD walk starts.
- With no partner the every-20th call has `T=000137 X=000140` (the earlier file). In this run that form
  appears only once, at 334.234, after CONNECT-TO's 7DCON had ended the connection. While the TAD is
  connected, every call has T=177777B.

## 3. The FD walk, every trace line (B, 105.654-105.763)

```
105.654 [GMON 200B] P=113357 A=000011 D=002505 T=040015 X=000011   XFRCV+XFWAK, port 11B (as before each HOLD)
105.654 [GRET 200B] P+1 A=000011 D=002505 T=000000 X=000011
105.655 [GMON 200B] P=113357 A=000144 D=002505 T=000026 X=061207   function 26B, A = 100 (the partner's system)
105.655 [GRET 200B] P+1 A=000012 D=000144 T=000001 X=177777
105.655 [GMON 200B] P=113357 A=000006 D=000144 T=000002 X=061207   XFGET, A = 6: a 6-byte buffer
105.655 [GRET 200B] P+1 A=161616 D=000144 T=000001 X=061207
105.655 [GMON 200B] P=113357 A=161616 D=000011 T=000010 X=000011   XFSCM
105.655 [GRET 200B] P+1 A=161616 D=000011 T=000001 X=000011
105.655 [GMON 200B] P=113357 A=000000 D=000002 T=000005 X=176400   XFWHD (000000 000002 176400 = the FD header)
105.656 [GRET 200B] P+1 A=000000 D=000002 T=000001 X=176400
105.656 [GMON 200B] P=113357 A=000144 D=002505 T=121014 X=000011   XFSND 121014B (XFWTF+XFSEC+XFHIP), X = port 11B
105.674 ... (another program's 347B / 267B)
105.763 [GMON 200B] P=113357 A=000011 D=002505 T=040015 X=000011   the next XFRCV+XFWAK
105.763 [GMON 104B] P=114762 A=111151 ...                          the next HOLD
```

- The walk starts at once when a HOLD ends; no HOLD comes between the HOLD and the walk.
- The FD's XFSND with XFWTF has no return line before the next call 0.107 s later. FD crossed the wire at
  105.661. The extra 0.11-0.20 s per round is the walk's time, mostly the XFSND. What XFWTF waits for there
  (the link's acknowledgement is the candidate) is NOT MEASURED.
- The buffer is 6 bytes (XFGET A = 6). The earlier XMCSM 0006h on the wire agrees.
- The sender is TADADM's port 11B, which is 04EBh on the wire in the earlier file.
- What function 26B is was not looked up.

## 4. Why 19: the carve

Segment 036 S3TAD (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/036-S3TAD/036-S3TAD.asm`),
the step routine 114715B and the routine that makes the list again, 115005B. Read, not run:

- 114725B-114734B: index -1 -> `MIN` the counter (111147B). If it is not 0, HOLD (114757B). If it is 0, `JPL` to
  115005B with return address 114734B (`JMP` to the HOLD).
- 115005B saves L at 115004B. Its end, 115113B-115123B: if the list it made is empty (115002B = 0),
  `JMP I 115004B` returns to 114734B, the HOLD. Otherwise it stores the count as the limit (111145B), 0 as the
  index (111146B), and **`MIN 115004B`**: the return address +1. `JMP I` then lands at 114735B, the walk
  itself.

So with TADs in the list, the call that makes the list has no HOLD. It goes straight into the walk, one FD per
call, and the call after the walk counts the counter from -20 to -19 and HOLDs. A round is then 19 HOLDs
(-19 ... 0) plus the walk: **19 x 3 s + the walk = 57.1-57.2 s, as measured.** With an empty list the call
HOLDs, so a round is 20 HOLDs (60.0 s, as measured alone). That HOLD comes straight after the list loop
(`SAT 137`), which fits the `T=000137 X=000140` seen alone; that the registers come from there was not traced.

This also fits the first FD's time. It depends on where the 20-count stood when the TAD was connected:
47.98 s after the TAD opened here, 11.9 s in the first run.

## Still open

- Which TADs the walk takes (the check at 110006B and the table at 110425B were not read). Only a partner on
  another system was measured. Whether a partner on the same system gets the poll FD is NOT MEASURED.
- What XFWTF waits for on the FD's XFSND (0.1-0.2 s here).
- Function 26B in the walk.
