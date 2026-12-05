# XMSG on lane 2: XROUT service 121B, XSNSP, and a connection port with no seat left (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probe `tools/image/nd100-probes/MONYC.MAC` (the table interpreter of
MONYB). MAC gave no diagnostic. Each row: the case letter, N (P+1), then A D T X after the call
(octal); a line that starts with a space is the read buffer.

Why: nd-lang's OCHATSV (the ND-500 chat server, linked with the real XMP-500-B02) stopped in sintranx
at "XROUT: service 121B is not built" right after it refused a second client's join. 121B = 81 decimal
= XSNSP, "New service point(s) (increment/decrement in SP's)" (NDInsight
`SINTRAN/XMSG/XMSG-PL-VALUES-L.INCL` line 189); Communication Guide ND-60.134.2 section 4.4.2.3:
parameter 1 "No of new free connections". Its letter, from the sintranx MON-LOG of OCHATSV (XMPINFC:
XFGET 10B, XFWRI 8 bytes through 512B, XFSND T 2014B, X the connection port 3): bytes
`000 121 000 004 001 002 000 001` - serial 0, service 121B, length 4, parameter 1 of 2 bytes = 1.

## MONYC

The connection port has ONE seat: the XSCRS letter of MONYB with parameter 2 = 1 (bytes
`002 002 000 001`) and parameter 3 = 1.

A XFOPN P1, B XFGET 24B, C XFWRI the XSCRS letter, D XFSND 2014B X P1, E XFRCV 100015B P1, F XFREA 24B,
G XFREL -1, H XFOPN P2, I XFGET 16B, J XFWRI an XSLET to `*CHAT` with `HI` (14 bytes), K XFSCM P2,
L XFSND 2014B X P2 (takes the seat), M XFRCV 100015B P1, N XFREA, O XFREL -1, P-S the same XSLET again
(no seat left), T XFGET 10B, U XFWRI the XSNSP letter, V XFSCM P1, W XFSND 2014B X P1, X-`[` the same
XSLET again, `\` XFRCV 100015B P1, `]` XFREA, `^` XFREL -1, `_` XFRCV P1 no wait, `` ` `` XFREA,
a XFREL -1, b XFRCV P2 no wait, c XFREA, d XFREL -1, e XFDCT.

```
A N 000007 000000 000001 000000
B N 161610 000000 000001 000000
C N 000277 000024 000001 000000
D N 000001 000000 000001 000007
E N 021641 161610 000002 000004
F N 000324 000004 000001 000000
 051400 000000 000000 000000 000000
G N 177777 000000 000001 000000
H N 000010 000000 000001 000000
I N 161610 000000 000001 000000
J N 000311 000016 000001 000000
K N 161610 000010 000001 000000
L N 000001 000000 000001 000010
M N 022156 161610 000002 000016
N N 000324 000016 000001 000000
 075501 000010 177405 025103 044101 052000 044111
O N 177777 000000 000001 000000
P N 161610 000000 000001 000000
Q N 000311 000016 000001 000000
R N 161610 000010 000001 000000
S N 000001 000000 000001 000010
T N 161613 000000 000001 000000
U N 000320 000010 000001 000000
V N 161613 000007 000001 000000
W N 000001 000000 000001 000007
X N 161616 000000 000001 000000
Y N 000311 000016 000001 000000
Z N 161616 000010 000001 000000
[ N 000001 000000 000001 000010
\ N 021641 161613 000002 000004
] N 000324 000004 000001 000000
 000000 000000 177405 025103 044101 052000 044111
^ N 177777 000000 000001 000000
_ N 022156 161616 000002 000016
` N 000324 000016 000001 000000
 075501 000010 177405 025103 044101 052000 044111
a N 177777 000000 000001 000000
b N 022156 161610 000002 000016
c N 000324 000016 000001 000000
 075436 000010 177405 025103 044101 052000 044111
d N 177777 000000 000001 000000
e N 000000 000000 000001 000000
```

## What it shows

- One seat is one letter: L's letter reached P1 (M), S's did not.
- **A letter with no seat left comes back to its sender** (b): on P2, type XMROU (T 2), the same element
  (161610B), the whole 14 bytes with byte 1 = 036B = 30 (XRBUS, "Service points busy",
  `XMSG-PL-VALUES-L.INCL` line 276, decimal there), A P2's own hashed magic number. It was sent with
  XFROU alone (not secure) and still came back - unlike a letter to a name nobody holds, which is
  released (MONXS).
- **XSNSP is answered on the connection port** (`\`): type XMROU, the same element (161613B), 4 bytes:
  serial 0, status 0 (XRSOK), length 0; A P1's own hashed magic number (as E).
- **It gives a seat back:** the XSLET sent after it (`[`) reached P1 (`_`: 14 bytes, A P2's hashed
  magic).

## The first run (a probe fault, kept because it was measured)

The first MONYC run had the XSNSP parameter word written as `001002` - bytes `002 002`, parameter 2,
not 1. Rows A to W as above (the same answers); then:

```
\ N 021622 161613 000002 000004
] N 000324 000004 000001 000000
 000006 000000 177405 025103 044101 052000 044111
_ N 000007 000000 000000 000000
```

An XSNSP with parameter 2 and no parameter 1 is answered the same way with byte 1 = 6 (XRMMP, "Missing
mandatory parameter", `XMSG-PL-VALUES-L.INCL` line 252), and no seat was given: the XSLET sent after it
did not reach P1 (`_` T 0, the port empty), where in the second run the same row got it.

Not measured: a SECURE letter with no seat left; XSNSP with a count other than 1 (the Communication
Guide: the count is added; the COSMOS Programmer Guide ND-60.164.3, XMPINFC: "Increments (or
decrements)"), and from a port that is not a connection port; the free count as XMSG-COMMAND
`LIST-NAMES` shows it.

Built in ndmonlib (`src/support/mon_xrout.c`), test `xmsg` (27 checks failed before). The cases not
measured stop by name.
