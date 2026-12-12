# XMSG: the line cut while a letter is on it (lane 2, 2026-12-12)

What lane 2 (one SINTRAN L07 on nd100x, system 100) does with a letter it has sent but that has no
XMSG acknowledgement (03h) when the line goes, and when the line comes back.

## Set-up

`tools/image/lane2-innak.sh WORKDIR tools/xmsg-peer/scripts/cutM.txt full`, with
`AFTER_LINK="DEFINE-SYSTEM-ROUTE 901,903,100"` (lane 2's XMSG-COMMAND sends a letter to 901's XROUT).
The other side is `tools/xmsg-peer` as system 901 (D901, a friend). Peer script `cutM.txt`:
answer lane 2's 19h FFFF with a 13h, take the letter (LAPB RR, no XMSG ACK), 5 s later `cut 60`
(the peer closes the TCP connection and closes every reconnect for 60 s), then answer every 19h and
ACK every letter for 120 s. Three boots: M (no MID), N and P (`MID_AT=0 MID=LIST-SYSTEMS`: LIST-SYSTEMS
right after XMSG-COMMAND printed its error). In boot P the peer printed its start in wall-clock time,
so its log is set against the console's date stamps.

## Results

Boot P, peer times (peer start = wall 1797107314.04):
```
 74.337 100->901  19h FFFF
 74.359 901->100  13h FFFF
 74.462 100->901  0Eh 0000, the XSDSY letter (LAPB RR from the peer, no 03h)
 79.484 cut: TCP closed; lane 2 reconnected about once a second and was refused (read in boot M's log)
139.487 the line given back; 139.729 TCP connected (boot M: the peer's SABM, lane 2's UA)
139.7-259.9 nothing from lane 2: no 0Eh resend, no 19h
```
- The letter was **not sent again** after the line came back (boots M, N, P; 120 s watched each).
- XMSG-COMMAND printed `Error in communicating with XROUT.` / `XMSG Kernel error: Remote system is not
  accessible` (the text of a resend give-up, `xmsg-repeat-resend-2026-12-07.md`) **during the cut**: in boot P
  the console note after it is at wall 1797107414.03, which comes at least 1 s after the text (the script
  waits for 1 s of quiet). The letter went at wall 388.50 and the cut came at 393.52, so the error came about
  19-20 s after the cut and 24-25 s after the letter. Boot N: the note 26 s after the set-up note, the same.
  Whether the time runs from the letter (the 20 s resend interval) or from the cut is not separated by these
  runs: both fit.
- LIST-SYSTEMS right after the error (boots N and P, line still cut):
  `1611701  901  3  0  0  1  0  200  150  *<=--F  0/1` - State 3, Link 0, send 1, receive 0.
  At the end, line back for 120 s: `901  3  152173  0  1  0 ... *<=--F` - still State 3, the link back.
  (After a resend give-up with the line up it was State 0: `xmsg-innak-lane2-2026-12-12.md` section 6.)

## Files

- Peer: `tools/xmsg-peer/xmsg_peer.c` (new commands `cut SECONDS`; the start in wall-clock time), script
  `tools/xmsg-peer/scripts/cutM.txt`.
- Logs `/tmp/xm5/cutM`, `/tmp/xm5/cutN`, `/tmp/xm5/cutP` on the Linux disk, not kept.

## Open

- What starts the time of the error (letter or cut): a run with a cut at 15 s after the letter would separate
  them (error at 20 s from the letter, or at 20 s from the cut).
