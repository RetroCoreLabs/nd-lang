# XMSG on lane 2: XFREA and XFREL with bit 15 of T, and XFREA with X -1 at the end (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probes `tools/image/nd100-probes/MONXW.MAC` and `MONXX.MAC` (the
table interpreter of MONXV; a row's save cell takes A and then D). MAC gave no diagnostic. Each row:
the case letter, N (P+1), then A D T X after the call (octal); a line that starts with a space is
the first two words of BUF, set to 052525B before every call.

Why: the real PLANC-100 XECHO with the real XMP-100-1-B02 stops in sintranx at
"function XFREA (T 100006B ...) is not built (M59)". Its XMPOPNM sets bit 15 of its own flags
before XMPFRCV and keeps it for the XMPFREA (2 bytes of XROUT's answer) and the XMPFREL after it
(ndchat `src/docs/XMP-ROUTINE-CALLS.md`). Bit 15 is XFWTF in `XMSG-VALUES-L.SYMB`; what it does on a
read and a release was not known.

A first form of MONXW (one straight run of code) stopped at once with `STACK OVERFLOW AT 072412B`
and printed nothing; it was rewritten as a table, which ran.

## MONXW: bit 15 on XFREA (G H I K O) and XFREL (J)

A XFOPN P1, B XFP2M P1, C XFGET 20B, D XFWRI ABCD at 0, E XFSND to P1 from P1, F XFRCV P1,
G XFREA 100006B 2 bytes at 0, H at -1, I at -1 again (the end), J XFREL 100003B of the id,
K XFREA 100006B (none current), L XFGET 20B, M XFSND (length 0), N XFRCV P1, O XFREA 100006B,
P XFREA 6, Q XFREL 3, R XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001603 000001 000000
C N 161610 000000 000001 000000
D N 000267 000004 000001 000000
E N 000001 001603 000001 000007
F N 021603 161610 000001 000004
G N 000271 000002 000001 000000
 041102 052525
H N 000271 000002 000001 177777
 041504 052525
I N 000271 000002 000001 177777
 041102 052525
J N 161610 000000 000001 000000
K N 000271 000002 177765 000000
 052525 052525
L N 161610 000000 000001 000000
M N 000001 001603 000001 000007
N N 021603 161610 000001 000000
O N 000271 000000 000001 000000
 052525 052525
P N 000271 000000 000001 000000
 052525 052525
Q N 161610 000000 000001 000000
R N 000000 000000 000001 000000
```

## MONXX: the same with T 6 in G H I, and two more reads at -1 (J K)

L XFREL 100003B, M XFREA 100006B (none current), N-P the length-0 message, Q XFREA 100006B,
R XFREA 6, S XFREL 3, T XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001603 000001 000000
C N 161610 000000 000001 000000
D N 000267 000004 000001 000000
E N 000001 001603 000001 000007
F N 021603 161610 000001 000004
G N 000271 000002 000001 000000
 041102 052525
H N 000271 000002 000001 177777
 041504 052525
I N 000271 000002 000001 177777
 041102 052525
J N 000271 000002 000001 177777
 041504 052525
K N 000271 000002 000001 177777
 041102 052525
L N 161610 000000 000001 000000
M N 000271 000002 177765 000000
 052525 052525
N N 161610 000000 000001 000000
O N 000001 001603 000001 000007
P N 021603 161610 000001 000000
Q N 000271 000000 000001 000000
 052525 052525
R N 000271 000000 000001 000000
 052525 052525
S N 161610 000000 000001 000000
T N 000000 000000 000001 000000
```

## What it shows

- Bit 15 on XFREA and XFREL makes no difference in any case measured: G H I with T 100006B (MONXW)
  and T 6 (MONXX) gave the same registers and bytes; a length-0 message gave T 1, D 0, nothing
  written, with and without it (MONXW O, P; MONXX Q, R); XFREL 100003B gave T 1, A as loaded, as
  XFREL 3 (MONXW J, Q).
- XFREA with X -1 at the end of a received message starts again at byte 0: after AB and CD of a
  4-byte message the next read gave AB, then CD, then AB (MONXW I; MONXX I, J, K).
- XFREA 100006B with no current message (after XFREL): T 177765B (XENDM), A D X as loaded (MONXW K,
  MONXX M). XFREA T 6 with none current was not measured.
- XROUT's answer to XMPOPNM's XSNAM: its byte 0 is the letter's serial echoed (MONXT, this folder's
  `xmsg-names-2026-12-05.md`), and XMPOPNM's serial is 123B `S`, so XMPOPNM's test "byte 0 = S"
  holds for the answer as ndmonlib gives it.

## MONXY: XFREL of -1, as XMPOPNM makes it after its XFREA

RXECHO in sintranx, after the XFREA above was built, stopped at XFREL T 100003B, A 177777B, D 2,
X 104B. Probe `MONXY.MAC`: A XFOPN, B XFP2M, C XFGET 20B, D XFWRI ABCD, E XFSND to P1, F XFRCV,
G XFREA 100006B 2, H XFREL 100003B -1 (D 2 X 104B), I the same again, J XFREA 100006B, K-N
another message received, O XFREL 3 -1, P again, Q XFGET 20B, R XFREL 100003B -1 (the program's
own XFGET message), S XFREA 6, T XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001641 000001 000000
C N 161610 000000 000001 000000
D N 000267 000004 000001 000000
E N 000001 001641 000001 000007
F N 021641 161610 000001 000004
G N 000271 000002 000001 000000
 041102 052525
H N 177777 000002 000001 000104
I N 177777 000002 177765 000104
J N 000271 000002 177765 000000
 052525 052525
K N 161610 000000 000001 000000
L N 000267 000004 000001 000000
M N 000001 001641 000001 000007
N N 021641 161610 000001 000004
O N 177777 000000 000001 000000
P N 177777 000000 177765 000000
Q N 161610 000000 000001 000000
R N 177777 000000 000001 000000
S N 000271 000002 177765 000000
 052525 052525
T N 000000 000000 000001 000000
```

- XFREL of -1 releases the current message, received (H, O) or the program's own XFGET (R):
  T 1, A D X as loaded; with none current XENDM, A D X as loaded (I, P). Bit 15 makes no difference.
- XFREA T 6 with no current message: XENDM, A D X as loaded (S).

Built in ndmonlib (`mon_200B_XMSGFunction.c`, `mon_xmsg.c` `mon_xmsg_read`), test `calling` (7
checks failed before; XFREL -1 and XFREA T 6 with none current, 8 more).
