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
  Boot Q (below) separates them: the time runs from the letter.
- LIST-SYSTEMS right after the error (boots N and P, line still cut):
  `1611701  901  3  0  0  1  0  200  150  *<=--F  0/1` - State 3, Link 0, send 1, receive 0.
  At the end, line back for 120 s: `901  3  152173  0  1  0 ... *<=--F` - still State 3, the link back.
  (After a resend give-up with the line up it was State 0: `xmsg-innak-lane2-2026-12-12.md` section 6.)

## Boot Q: the cut 15 s after the letter

Same set-up, peer script `cutQ.txt` (`cutM.txt` with `sleep 15` before the cut), `MID_AT=0 MID=LIST-SYSTEMS`.
Peer start = wall 1797108436.30.
```
 85.620 100->901  19h FFFF
 85.736 100->901  0Eh 0000, the letter (LAPB RR, no 03h)      wall 522.04
100.775 cut                                                    wall 537.07
160.777 the line given back; 160.968 TCP connected, SABM/UA
161.1-281.1 nothing from lane 2 but a LAPB RR at 191.199: no 0Eh resend, no 19h
```
- XMSG-COMMAND printed `Error in communicating with XROUT.` / `XMSG Kernel error: Remote system is not
  accessible` during the cut. The console note after it is at wall 548.42, at least 1 s after the text: the
  error came at most 25.4 s after the letter and at most 10.4 s after the cut. Timed from the cut it would
  have come 19-20 s after the cut (boots M, N, P), that is at wall 556 or later: it did not. Timed from the
  letter it fits boots M, N, P (at most 24.5 s, boot P) and Q (at most 25.4 s).
- **So the error time runs from the letter: about 25 s after it** (upper bounds 24.5 s in boot P and 25.4 s in boot Q;
  the earliest the text can be was not read in any run).
- The letter was not sent again after the line came back (120 s watched).
- LIST-SYSTEMS during the cut: `901  3  0  0  1  0  200  150  *<=--F  0/1` (State 3, Link 0); after the line
  came back: `901  3  152173  0  1  0  200  150  *<=--F  0/1` (State 3). As in boots N and P.

## In ndmonlib

ndmonlib 1b35c19 (`mon_xmsg_net.c` `CUT_RETURN_MS`): a letter on the line without its acknowledgement when
the line is cut goes back to its sender as XMTRE with XERNA (-25) 25 s after it was sent and is never sent
again; test `xmsg_net` `test_line_cut_with_letter`. That the program gets XMTRE/XERNA is taken from the
resend give-up's MON trace (`xmsg-repeat-resend-2026-12-07.md` section 3), whose console text is the same;
no MON trace was taken in these cut runs. Still named stops there: more than one message on the line,
messages waiting for the reachability exchange or room, a line back before the letter was returned. The
State column (3 during and after the cut) is not modelled by ndmonlib.

## Files

- Peer: `tools/xmsg-peer/xmsg_peer.c` (new commands `cut SECONDS`; the start in wall-clock time), script
  `tools/xmsg-peer/scripts/cutM.txt`, `tools/xmsg-peer/scripts/cutQ.txt`.
- Logs `/tmp/xm5/cutM`, `/tmp/xm5/cutN`, `/tmp/xm5/cutP`, `/tmp/xm6q` on the Linux disk, not kept.

## Open

- The earliest moment of the error text (only an upper bound was read in every run).
- More than one letter on the line, and a line given back before the letter is returned.
