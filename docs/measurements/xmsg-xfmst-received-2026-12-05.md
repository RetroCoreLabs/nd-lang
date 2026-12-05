# XMSG on lane 2: XFMST of a received message (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probe `tools/image/nd100-probes/MONXZ.MAC` (the table interpreter of
MONXY: each row is T A D X of one MON 200B, a cell for the A and D it gives, and how many words of
the read buffer to print). MAC gave no diagnostic. Each row: the case letter, N (P+1), then A D T X
after the call (octal); a line that starts with a space is the read buffer.

Why: the real PLANC-100 XECHO with the real XMP-100-1-B02 (`RXECHO` in sintranx) took RXPING's
letter and stopped at XMPFMST: XFMST, T 11B, A 161610B (the element its XFRCV gave). The manual
(Communication Guide ND-60.134.2 4.3.2.12): "T::XFMST; A::MESAD; AD::MAGNO; X::NBYTES", the type in T.
What a received message gives was not measured.

## MONXZ

A XFOPN P1, B XFGET 14B, C XFWRI the XSNAM letter of XMPOPNM (XECHO), D XFSND 2014B X P1, E XFRCV P1
(XROUT's answer), F XFREL of it, G XFOPN P2, H XFP2M P2, I XFP2M P1, J XFGET 22B, K XFWRI the XSLET
letter of XPING (to XECHO, PING 1), L XFSCM M P2, M XFSND 2014B X P2, N XFRCV P1 (the letter),
O XFMST of its element, P XFMST -1, Q XFREA 22B, R XFMST of the element again, S XFREL of it,
T XFMST of the released element, U XFGET 4, V XFWRI 4 bytes, W XFSND to P1's magic (from I) X P2,
X XFRCV P1, Y XFMST of its element, Z XFMST -1, [ XFREL of it, \ XFDCT.

```
A N 000007 000000 000001 000000
B N 161610 000000 000001 000000
C N 000277 000014 000001 000000
D N 000001 000000 000001 000007
E N 021611 161610 000002 000004
F N 161610 000000 000001 000000
G N 000010 000000 000001 000000
H N 000144 002166 000001 000000
I N 000144 001611 000001 000000
J N 161610 000000 000001 000000
K N 000305 000022 000001 000000
L N 161610 000010 000001 000000
M N 000001 000000 000001 000010
N N 022166 161610 000002 000022
O N 000144 002166 000002 000022
P N 000144 002166 000002 000022
Q N 000316 000022 000001 000000
 075501 000010 177405 054105 041510 047400 050111 047107 020061
R N 000144 002166 000002 000022
S N 161610 000000 000001 000000
T N 161610 000000 177763 000000
U N 161610 000000 000001 000000
V N 000277 000004 000001 000000
W N 000001 001611 000001 000010
X N 022166 161610 000001 000004
Y N 000144 002166 000001 000004
Z N 000144 002166 000001 000004
[ N 161610 000000 000001 000000
\ N 000000 000000 000001 000000
```

## What it shows

- XFMST of the XSLET letter XROUT delivered to the named port (O): T 2 (XMROU), A D 000144 002166B,
  X 22B (18, its length). A D is P2's magic number, the same as XFP2M of P2 gave (H): the letter's
  SENDER, not XROUT.
- The same by -1, the current message (P), and after XFREA (R).
- XFMST of a message sent straight to the port (Y, Z): T 1 (XMTNO), A D the sender's magic, X 4.
- XFMST of a released element (T): T 177763B, A D X as loaded. 177763B = -13 = XEBFC ("Message is
  in a queue", `XMSG-PL-VALUES-L.INCL` line 133), as XFREL of a freed element gives (MONXO E).
- Not measured: XFMST of another program's message.

Built in ndmonlib (`mon_200B_XMSGFunction.c`, `mon_xmsg.c` `mon_xmsg_status`), tests `calling`
(3 checks failed before) and `xmsg`.
