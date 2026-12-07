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
