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

## Boot R: the line back before the letter is returned

Same set-up, peer script `tools/xmsg-peer/scripts/cutR.txt`: the cut 2 s after the letter and only
8 s long, then every 19h answered and every letter ACKed. Peer times (peer start = wall 1797114545.96):
```
 60.314 100->901  19h FFFF;  60.325 901->100 13h FFFF
 60.427 100->901  0Eh, the letter (LAPB RR, no 03h)
 62.452 cut;  70.454 the line given back; 70.469 TCP connected, SABM/UA both ways
 80.324 100->901  0Eh, the same letter: the same bytes, Flags1 and checksum (D9F5), in a new I-frame
 80.324 901->100  03h, the ACK;  nothing more from lane 2 to 190.8 s
```
- The letter was **sent again 19.90 s after the first send**, 9.9 s after the line came back. That is the
  resend period measured with the line up (19.83-19.93 s, `xmsg-repeat-resend-2026-12-07.md`): the
  ordinary resend timer ran on through the cut, and its first resend went out on the line that was back.
- No error was printed: `Error in communicating with XROUT` did not come (the 25 s return of boots M-Q
  did not happen with the letter ACKed at 19.9 s).
- XMSG-COMMAND gave no `Ok` and no prompt within 120 s after `DEFINE-SYSTEM-ROUTE`: the peer ACKs but
  never answers the letter as 901's XROUT would, so the command waits for that answer. LIST-SYSTEMS typed
  40 s and later went into that wait (no `XROUT system?`), so the State column was not read in this boot.
- One boot only. Whether the resend is timed from the first send or the cut return (25 s) would also
  fire on a line back between 20 s and 25 s was not measured.

### Boot R again (2026-12-13): the Flags1 values, for the libxmsg resend list

Same set-up and script (`cutR.txt`, peer built from `tools/xmsg-peer`), run `/tmp/xm9/cutR`. Peer times:
```
 71.916 100->901  09 00 21 13 00 19 03 85 00 64 FF FF 00 01 DA E9                 19h, Flags1 FFFF
 71.927 901->100  09 20 21 13 00 13 00 64 03 85 FF FF 00 01 DA EF                 13h
 72.030 100->901  09 22 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5                 0Eh, Flags1 0000, Flags2 0100
                  21 00 82 C4 03 85 00 00 00 64 04 A8 01 00 01 4A 00 08 01 02 03 87 02 02 00 64
 74.055 cut (8 s); 82.212-82.314 SABM/UA both ways
 91.944 100->901  09 00 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5  (the same 28 + body bytes)
 91.944 901->100  03h, Flags1 0000: the ACK
```
- **Flags1 before the cut: 0000** (the first datagram after the 19h/13h exchange). **On the resend: 0000**,
  every byte of the SINTRAN header, the sub-header and the body the same; only the LAPB control byte is new
  (09 22 before, 09 00 after the line's SABM/UA). The resend came 19.91 s after the first send.
- In boot S below (no cut before the resend) the resend at 148.659 was the same bytes again, 19.87 s after
  the first.

### Boot S (2026-12-13): two letters waiting at the cut

`lane2-innak.sh` with `TWO="DEFINE-SYSTEM-ROUTE 901,903,100;DEFINE-SYSTEM-ROUTE 901,904,100"`: terminal 2 (telnet)
logs in and starts XMSG-COMMAND, then one line is typed on the console and one on terminal 2 without a wait.
Peer script `tools/xmsg-peer/scripts/cutS.txt`: no ACK, cut 2 s after the second copy of the letters, 8 s
long, then every letter ACKed. Run `/tmp/xm9/cutS2` (boot S itself, `/tmp/xm9/cutS`, got no second letter:
terminal 2 never logged in).
```
 67.950 100->901  09 22 ... 0Eh Flags1 0000, port 0568, body ... 03 88 ...   (901,904 - terminal 2's)
 67.950 100->901  09 24 ... 0Eh Flags1 0001, port 04F3, body ... 03 87 ...   (901,903 - the console's)
 87.884 100->901  09 26 ... the 0000 letter again, the same bytes
 87.884 100->901  09 28 ... the 0001 letter again, the same bytes
 89.905 cut (8 s); 97.907 the line given back
107.779 100->901  09 00 ... the 0000 letter again;  901->100 03h Flags1 0000
107.779 100->901  09 02 ... the 0001 letter again;  901->100 03h Flags1 0001
```
- **Both letters were on the line at once** (the second did not wait for the first's ACK), with Flags1
  0000 and 0001.
- **Both were resent, in the same order, with the same Flags1 and the same bytes**, every 19.9 s
  (87.884, then 107.779, the second after the line came back); only the LAPB control byte is new.
- After the two ACKs nothing more came from lane 2 to the end (218 s). What the two programs printed
  after the ACKs was not read.

### A repeat the peer already has

Not measured again here. `xmsg-repeat-resend-2026-12-07.md` section 1 (lane 2 as the receiver, peer
`xmsg-peer` as 901): a repeat of a letter lane 2 had taken and ACKed, Flags1 0000 again, got a LAPB RR only:
no second 03h, no error frame, no second delivery (no second XROUT reply); the next letter at 0001 was ACKed and
answered at once. Its rule table: Flags1 equal to the expected value is taken; 1..3FFF ahead gives an error
frame 07 XENSE (FFDE); a value behind (4000..7FFF, the repeat of the last one taken is 7FFF) is dropped
without a word.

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
- More than one letter on the line: boot S above (both resent, same order and Flags1).
- Building boot R in ndmonlib needs libxmsg to keep its resend queue over a lost transport (today
  `xmsg_node_transport_lost` drops it, mon_xmsg_net.c `CUT_RETURN_MS` comment), so the resend goes out
  at its ordinary time with the same Flags1. Until then ndmonlib's `mon_xmsg_net_link_back` stops by
  name on a line back with a letter not yet returned.
- The State column after boot R (LIST-SYSTEMS was stuck behind XMSG-COMMAND's wait).
