# XMSG on lane 2: the functions TADADM and CONNECT-TO use (2026-12-06)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`, user SYSTEM, a
background program. Run by Claude for the owner. No real ND hardware. Probe
`tools/image/nd100-probes/MONYG.MAC` (the table interpreter of MONYB). MAC gave no diagnostic. Each
row: the case letter, N (P+1), then A D T X after the call (octal); a line that starts with a space
is the read buffer.

Why: TADADM and CONNECT-TO use XMSG functions ndmonlib did not have (sintranx
`src/docs/analysis-tadadm-connect-to.md`, "What ndmonlib lacks"): XFPRV, XFRRH, XFWHD, XFPST, XFALM,
and XFSND with XFSEC+XFHIP+XFWTF and with XFROU+XFSEC.

## Cases

A XFOPN, B XFP2M P1, C XFPRV A -1 (TADADM's form), D XFPRV A 010214B (the password XFDUM gives),
E XFPRV A 0, F XFPST P1 (empty), G XFRRH P1 (empty), H XFGET 10B, I XFWHD A D X = `ABCDEF`,
J XFMST -1, K XFRHD -1, L XFSND 121014B to P1, M XFPST P1, N XFRRH P1, O XFREA 6 at 0, P XFREL -1,
Q XFALM A 10B X 2, R XFGET 20B, S XFWRI the XSNAM letter of TADADM `00 42 00 08 FF 07 "*TADADM"`
(13 bytes), T XFSND 003014B (A 0, X P1), U XFRCV P1, V XFREA 10B, W XFREL -1, X XFGET 10B,
Y XFWHD `ABCDEF`, Z XFSND 14B to P1, `[` XFRRH 100040B P1, `\` XFREA 6 at 0, `]` XFREL -1, `^` XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001622 000001 000000
C N 177777 000000 000001 000000
D N 010214 000000 000001 000000
E N 000000 000000 000001 000000
F N 000007 000000 000000 000000
G N 000007 000000 000000 000000
H N 161610 000000 000001 000000
I N 040502 041504 000001 042506
J N 000000 000000 000001 000006
K N 040502 041504 000001 042506
L N 000001 001622 000001 000007
M N 021622 161610 000003 000001
N N 021622 161610 000003 040502
O N 000306 000006 000001 000000
 040502 041504 042506
P N 177777 000000 000001 000000
Q N 000010 000000 000001 000002
R N 161616 000000 000001 000000
S N 000277 000015 000001 000000
T N 000001 000000 000001 000007
U N 021622 161616 000002 000004
V N 000306 000004 000001 000000
 000000 000000 042506 000000
W N 177777 000000 000001 000000
X N 161613 000000 000001 000000
Y N 040502 041504 000001 042506
Z N 000001 001622 000001 000007
[ N 021622 161613 000001 040502
\ N 000306 000006 000001 000000
 040502 041504 042506
] N 177777 000000 000001 000000
^ N 000000 000000 000001 000000
```

## What it shows

- **XFPRV** (C, D, E): T 1, A D X as loaded, for A -1, the password and 0, from a SYSTEM background
  program. An RT program and another user were not measured.
- **XFPST** (F, M): an empty port T 0, A D as loaded, X 0. One message queued: T its type, A the
  sender's hashed magic number (as XFRCV gives it), D its id, X 1 (the queue length); the message
  stays queued (N received it).
- **XFRRH** (G, N, `[`): an empty port T 0, A D X as loaded. A message: T its type, A the sender's
  hashed magic number, D its id, X its bytes 0 and 1. With XFWTF and a message queued the same.
  The message is then current and XFREA reads it from 0 (O, `\`).
- **XFWHD** (I, Y): T 1, A D X as loaded. On a new 10B buffer the length is then 6 (J), and XFRHD
  gives the six bytes (K).
- **XFSND 121014B** (L), XFSEC + XFHIP + XFWTF, to an open port of the program: T 1, A 1, D X as
  loaded, at once. It arrives as type 3, XMTHI (M, N).
- **XFALM** (Q): T 1, A D X as loaded. The two messages were taken from the free space: an XFGET 20B
  got the next element 161616B (R), and an XFGET 10B, the allocated size, got 161613B, the second
  of the two (X).
- **XFSND 003014B** (T), XFROU + XFSEC, A 0: T 1, A 1, D X as loaded. XROUT's answer to the XSNAM
  letter was queued at once (U: T 2 XMROU, the letter's own id, X 4) and is 4 bytes of 0 (V; the
  read buffer keeps its old third word past the 4 bytes).

## MONYT: XFSND 021014B (XFSEC + XFHIP, no XFWTF) to a port of this system (2026-12-07)

Why: COS-CONN-TO-E02, from its ESCAPE handler in sintranx (P 120455B), sends with T 021014B, A 144B (system
100), X 2; ndmonlib stopped that by name. `tools/image/nd100-probes/MONYT.MAC` is MONYG with case L's T
changed from 121014B to 021014B, everything else the same. Lane 2, a fresh private copy of the pack, user
SYSTEM, background. The lines that matter (the whole run printed A to ^ as MONYG did, with port 7 and
random part 001753B):

```
L N 000001 001753 000001 000007
M N 021753 161610 000003 000001
N N 021753 161610 000003 040502
```

- L: T 1, A 1, D X as loaded, at once: the same answer as 121014B.
- M, N: the port holds it as XMTHI (T 3), A the sender hashed (020000B XOR the random part): the same as
  with 121014B. XFWTF makes no difference to a send that is delivered on this system.
- Not measured: XFHIP alone (T 020014B) to this system, and 021014B to a closed port.

## MONZA: XFSND to magic number -1 (2026-12-07)

Why: COS-CONN-TO-E02's ESCAPE handler in sintranx (P 120455B) makes 13B, XFSCM of the message its TAD port
sent it last, XFWRI (0, 2, 013400B), then XFSND 021014B with A D = -1 ("the last sender"); ndmonlib stopped
that by name. `tools/image/nd100-probes/MONZA.MAC` (MONYT's table and printing) opens three ports; P2 and P3
each send one message to P1; P1 receives both, sets the FIRST one current again with XFSCM (D = P1) and sends
it to -1. Then an XFGET message, never received, is sent to -1. Lane 2 (nd100x, emulated, no real ND
hardware), the nd-lang session, a fresh private copy of the pack, user SYSTEM, background. The whole run
(case, N for the normal return, A D T X after the call):

```
A N 000007 000000 000001 000000      XFOPN P1
B N 000010 000000 000001 000000      XFOPN P2
C N 000011 000000 000001 000000      XFOPN P3
D N 000144 001750 000001 000000      XFP2M P1
E N 000144 002041 000001 000000      XFP2M P2
F N 000144 002356 000001 000000      XFP2M P3
G N 161610 000000 000001 000000      XFGET 10B
H N 040502 041504 000001 042506      XFWHD
I N 000001 001750 000001 000010      XFSND 14B to P1 from P2
J N 161613 000000 000001 000000      XFGET 10B
K N 044512 045514 000001 046516      XFWHD
L N 000002 001750 000001 000011      XFSND 14B to P1 from P3
M N 022041 161610 000001 000006      XFRCV P1
N N 022356 161613 000001 000006      XFRCV P1
O N 161610 000007 000001 000000      XFSCM 161610B, port P1
P N 000001 177777 000001 000007      XFSND 021014B to -1 from P1
Q N 021750 161610 000003 000001      XFPST P2
R N 000011 000000 000000 000000      XFPST P3
S N 021750 161610 000003 000006      XFRCV P2
T N 000011 000000 000000 000000      XFRCV P3
U N 161616 000000 000001 000000      XFGET 10B
V N 000001 177777 000001 000007      XFSND 021014B to -1 from P1
W N 021750 161616 000002 000001      XFPST P1
X N 000010 000000 000000 000000      XFPST P2
Y N 000011 000000 000000 000000      XFPST P3
Z N 000000 000000 000001 000000      XFDCT
```

- P: T 1, A 1, D X as loaded (D stays 177777B). The message went to P2 (Q, S: T 3 XMTHI, A P1 hashed, the
  first message 161610B, 6 bytes) and P3 got nothing (R, T). So -1 is the current message's own sender, the
  FROM-PORT the Communication Guide ND-60.134.2 (4.6.2.3) lists in the message descriptor, not the port the
  task received from last (that was P3).
- V: a message from XFGET that was never received, sent to -1: T 1, A 1, D X as loaded, and it was on P1,
  the sending port itself, as type 2 (XMROU) (W). Why type 2 is not known.
- L: the second XFSND 14B to P1 (P2's message still queued there) answered A 2; I and P and V answered A 1.
  One case; whether A is the queue length at the receiver is not shown.

## MONZC: XFWRI after XFREA, the whole-message-read flag (2026-12-07)

Why: COS-CONN-TO-E02 reads each message from its TAD port whole (XFREA 2000B bytes at 0), sets it current
again with XFSCM and writes its next letter into it at 0. In sintranx the 13-byte letter with the log-in name
went into the 94-byte banner message and left with the 94-byte length; the TAD driver refused it. The
Communication Guide ND-60.134.2 4.3.2.4 says an XFREA that reads the last byte sets a whole-message-read flag,
and the next XFWRI sets the length to 0 first. `tools/image/nd100-probes/MONZC.MAC` (MONZA's table); lane 2, the
nd-lang session, a fresh private copy of the pack, user SYSTEM, background:

```
A N 000007 000000 000001 000000      XFOPN P1
B N 000144 001761 000001 000000      XFP2M P1
C N 161610 000000 000001 000000      XFGET 20B
D N 000307 000012 000001 000000      XFWRI 12B bytes at 0
E N 000316 000004 000001 000000      XFREA 4 at 0
F N 000307 000002 000001 000000      XFWRI 2 at 0
G N 000000 000000 000001 000012      XFMST -1
H N 000316 000012 000001 000000      XFREA 20B at 0
I N 000307 000002 000001 000000      XFWRI 2 at 0
J N 000000 000000 000001 000002      XFMST -1
K N 000316 000002 000001 000000      XFREA 20B at 0
L N 000307 000002 000001 177777      XFWRI 2 at -1
M N 000000 000000 000001 000002      XFMST -1
N N 000001 001761 000001 000007      XFSND 14B to P1 from P1
O N 021761 161610 000001 000002      XFRCV P1
P N 000316 000002 000001 000000      XFREA 20B at 0
Q N 000307 000015 000001 000000      XFWRI 13 bytes at 0
R N 000144 001761 000001 000015      XFMST -1
S N 177777 000000 000001 000000      XFREL -1
T N 000000 000000 000001 000000      XFDCT
```

- G: after a part read (4 of 12 bytes) a write of 2 at 0 left the length 12.
- J: after a read of all 12 bytes the same write gave 2: the length was set to 0 first, as the guide says.
- M: after a whole read, a write of 2 at -1 gave 2: it went to byte 0 (the displacement was 0, not 2).
- R: a received 2-byte message read whole, then 13 bytes written at 0: 13 (15B), not rounded up to even.
- Not measured: a read of 0 bytes; whether the flag goes with a message that is sent and received elsewhere;
  whether a later part read clears it.

## MONZD: XFSND to -1 of a received XMTHI message (2026-12-07)

Why: after the log-in through TAD 768, COS-CONN-TO-E02 sends a received high-priority (XMTHI) message back with
XFSND 001014B to -1. `tools/image/nd100-probes/MONZD.MAC` (MONZA's table); lane 2, the nd-lang session, a fresh
private copy of the pack, user SYSTEM, background:

```
A N 000007 000000 000001 000000      XFOPN P1
B N 000010 000000 000001 000000      XFOPN P2
C N 000144 001603 000001 000000      XFP2M P1
D N 000144 002070 000001 000000      XFP2M P2
E N 161610 000000 000001 000000      XFGET 10B
F N 040502 041504 000001 042506      XFWHD
G N 000001 001603 000001 000010      XFSND 021014B to P1 from P2
H N 022070 161610 000003 000006      XFRCV P1
I N 000001 177777 000001 000007      XFSND 001014B to -1 from P1
J N 021603 161610 000001 000001      XFPST P2
K N 000007 000000 000000 000000      XFPST P1
L N 021603 161610 000001 000006      XFRCV P2
M N 000000 000000 000001 000000      XFDCT
```

- H: received as XMTHI (T 3), A P2 hashed.
- I: T 1, A 1, D X as loaded; the message went to P2, its sender (J, L: T 1, an ordinary XMTNO message now,
  A P1 hashed, 6 bytes); P1 stayed empty (K).
