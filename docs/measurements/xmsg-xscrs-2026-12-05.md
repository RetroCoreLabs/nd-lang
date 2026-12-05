# XMSG on lane 2: XROUT service 120B, XSCRS (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probe `tools/image/nd100-probes/MONYB.MAC` (the table interpreter of
MONXY). MAC gave no diagnostic. Each row: the case letter, N (P+1), then A D T X after the call
(octal); a line that starts with a space is the read buffer.

Why: nd-lang's OCHATSV (the ND-500 chat server, linked with the real XMP-500-B02) stopped in sintranx
at "XROUT: service 120B is not built". 120B = 80 decimal = XSCRS, "Create service (name, init no of
SP's)" (NDInsight `SINTRAN/XMSG/XMSG-PL-VALUES-L.INCL` line 188; the next line, XSNSP = 81 = 121B,
agrees with `XSNSP=000121` in the L07 symbol list). Its letter, from the sintranx MON-LOG of OCHATSV
(XMPOPCN: XFGET 24B, XFWRI 20 bytes through 512B, XFSND T 2014B): serial `S`, service 120B, length
20B, parameter -1 of 5 bytes `*CHAT` and a fill byte, parameter 2 = 16, parameter 3 = 1.

## MONYB

A XFOPN P1, B XFGET 24B, C XFWRI the XSCRS letter (20 bytes), D XFSND 2014B X P1, E XFRCV 100015B P1,
F XFREA 24B, G XFREL -1, H XFOPN P2, I-K the same XSCRS from P2, L XFRCV 100015B P2, M XFREA, N XFREL -1,
O XFGET 16B, P XFWRI an XSLET letter to `*CHAT` with `HI` (14 bytes), Q XFSCM P2, R XFSND 2014B X P2,
S XFRCV P1 (no wait), T XFREA 16B, U XFREL -1, V XFRCV P2 (no wait), W XFDCT.

```
A N 000007 000000 000001 000000
B N 161610 000000 000001 000000
C N 000277 000024 000001 000000
D N 000001 000000 000001 000007
E N 021725 161610 000002 000004
F N 000320 000004 000001 000000
 051400 000000 000000 000000 000000
G N 177777 000000 000001 000000
H N 000010 000000 000001 000000
I N 161610 000000 000001 000000
J N 000277 000024 000001 000000
K N 000001 000000 000001 000010
L N 022062 161610 000002 000004
M N 000320 000004 000001 000000
 051403 000000 000000 000000 000000
N N 177777 000000 000001 000000
O N 161610 000000 000001 000000
P N 000311 000016 000001 000000
Q N 161610 000010 000001 000000
R N 000001 000000 000001 000010
S N 022062 161610 000002 000016
T N 000320 000016 000001 000000
 075501 000010 177405 025103 044101 052000 044111
U N 177777 000000 000001 000000
V N 000010 000000 000000 000000
W N 000000 000000 000001 000000
```

## What it shows

- XSCRS is answered as XSNAM (`xmsg-names-2026-12-05.md`): back on the sending port, type XMROU
  (T 2), the same element, 4 bytes: the serial `S`, status 0 (XRSOK), length 0 (E, F).
- The same XSCRS from another port: status 3 (XRDDF), the name is taken (L, M).
- An XSLET to `*CHAT` goes to the XSCRS holder's port as it was sent: type XMROU, 14 bytes, A the
  sender's hashed magic number (S, T). Nothing comes back to the sender (V).
- Not measured here: the seat count. That XROUT takes one seat for each letter it forwards to a
  connection port, and that only the port's owner gives them back (XSNSP, or closing the port), is
  the COSMOS Programmer Guide's (ND-60.164.3 section 3.3) and NDInsight's FA-server work; this probe
  sent one letter. A letter when no seat is left, XSCRS without parameters 2 and 3 or with another
  parameter 3, and XSNSP (121B) were not measured.

Built in ndmonlib (`mon_xrout.c`), test `xmsg` (74 checks failed before). A letter to a connection port
with no seat left, and the other XSCRS forms, stop by name.
