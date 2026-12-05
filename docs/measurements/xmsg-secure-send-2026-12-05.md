# XMSG on lane 2: XFSND with XFSEC to a magic number (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probe `tools/image/nd100-probes/MONYA.MAC` (the table interpreter of
MONXY). MAC gave no diagnostic. Each row: the case letter, N (P+1), then A D T X after the call
(octal); a line that starts with a space is the read buffer.

Why: after XFMST was built, the real PLANC-100 XECHO with the real XMP-100-1-B02 (`RXECHO` in
sintranx) wrote its answer `PONG 1`, made it current (XFSCM, D 1) and stopped at XMPSEND's XFSND:
T 001014B (XFSEC, bit 9, + XFSND), A D 001604B 000500B (the magic number XFMST gave), X 1.

## MONYA

A XFOPN P1, B XFOPN P2, C XFP2M P1, D XFGET 6, E XFWRI `PONG 1`, F XFSCM M P2, G XFSND 1014B to P1's
magic X P2, H XFRCV P1, I XFMST -1, J XFREA 6, K XFREL -1, L XFRCV P2, M XFCLS P1, N XFGET 6,
O XFWRI, P XFSCM M P2, Q XFSND 1014B to the closed P1's magic X P2, R XFRCV P2, S XFMST -1,
T XFREA 6, U XFREL -1, V XFDCT.

```
A N 000007 000000 000001 000000
B N 000010 000000 000001 000000
C N 000144 001624 000001 000000
D N 161610 000000 000001 000000
E N 000277 000006 000001 000000
F N 161610 000010 000001 000000
G N 000001 001624 000001 000010
H N 022075 161610 000001 000006
I N 000144 002075 000001 000006
J N 000302 000006 000001 000000
 050117 047107 020061
K N 177777 000000 000001 000000
L N 000010 000000 000000 000000
M N 000007 000000 000001 000000
N N 161610 000000 000001 000000
O N 000277 000006 000001 000000
P N 161610 000010 000001 000000
Q N 000000 001624 000001 000010
R N 021624 161610 000004 177755
S N 000144 001624 000004 000006
T N 000302 000006 000001 000000
 050117 047107 020061
U N 177777 000000 000001 000000
V N 000000 000000 000001 000000
```

## What it shows

- Secure XFSND to a held port (G): T 1, A 1, D X as loaded. The receiver gets it as an ordinary
  message (H): T 1 (XMTNO), A the sender's hashed magic, D the element sent, X 6; XFMST gives the
  sender's magic (I). Nothing comes back to the sender (L: T 0).
- Secure XFSND to the magic number of a port that has been closed (Q): T 1, A 0, D X as loaded.
  The message comes back to the sending port (R): T 4, A the hashed magic of the port it was sent
  TO, D the same element, X 177755B. 4 = XMTRE ("Return message (Abnormal condition)",
  `XMSG-PL-VALUES-L.INCL` line 111); 177755B = -19 = XEIMA ("Invalid magic number", line 139), in X
  where a received message has its length. XFMST of it (S): T 4, A D the destination's magic,
  X 6, the length. The bytes are as sent (T).
- Not measured: XFSEC to a magic number never given, or to one whose port is open again; XFSEC with
  other option bits; a non-secure XFSND to a closed port; a secure message whose receiver ends while
  it is current (guide 4.3.2.8).

Built in ndmonlib (`mon_200B_XMSGFunction.c`, `mon_xmsg.c` `mon_xmsg_send`), test `calling` (5 checks
failed before). After it, RXECHO and RXPING in sintranx ran the whole PING/PONG exchange.
