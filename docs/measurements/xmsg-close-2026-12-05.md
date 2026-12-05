# XMSG XFCLS of a port that has held messages, and of all ports (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER-C01 of the pack), a fresh copy of the pack and a fresh boot.
Columns: case, `N` (back at P+1) or `S` (skip return), then A D T X after the call, octal.

## Why

NOTIS-DS-NO-D04 stops in sintranx at its ninth XMSG call (sintranx MON-LOG call 29): MON 200B with
T=13B (XFCLS), A=1 (its port), D=072114B, X=063170B, after it sent its letter to XROUT, received the
answer and released it. MONXC (`xmsg-first-functions-2026-12-04.md`) measured only the close of a
port that never held a message.

The Communication Guide ND-60.134.2 (4.3.1.2): "Closes the specified local port. If A=-1, all
non-permanent ports will be closed. If A=-2, all ports, including permanently opened ones, will be
closed. When a port is closed, all 'non-secure' messages currently queued for that port are released,
while all 'secure' messages (as well as the port current message, if any) are set 'non-secure' and
returned to the sender."

## MONXJ

`tools/image/nd100-probes/MONXJ.MAC` (built from MONXH: the same letter, send and receive; its header
lists the cases). Every XFCLS is made with D=072114B X=063170B, as NOTIS-DS-NO-D04 loads them.

```
A N 000007 000000 000001 000000    XFOPN: P1 = 7
B N 161610 000000 000001 000000    XFGET 2000B
C N 000427 000132 000001 000000    XFWRI the letter
D N 000001 000132 000001 000007    XFSND XFSEC+XFROU+XFRRO to XROUT
E N 021663 161610 000002 000132    XFRCV XFWAK: XROUT's answer
F N 161610 000000 000001 000000    XFREL of it
G N 000007 072114 000001 063170    XFCLS P1 (NOTIS-DS call 29): T 1, A D X as loaded
H N 000007 072114 177752 063170    XFCLS P1 again: T 177752B (XEIPN), A D X as loaded
I N 000007 000000 000001 000000    XFOPN: P2 = 7 again
J N 161610 000000 000001 000000    XFGET
K N 000427 000132 000001 000000    XFWRI
L N 000001 000132 000001 000007    XFSND to XROUT
M N 000007 072114 000001 063170    XFCLS P2 with the answer queued, not received: T 1
N N 000007 000000 000001 000000    XFOPN: P3 = 7 again
O N 000007 001777 000000 000001    XFRCV on P3: T 0 (empty; A 7, as loaded)
P N 161610 000000 000001 000000    XFGET: 161610B, the answer's element is free again
Q N 000427 000132 000001 000000    XFWRI
R N 000001 000132 000001 000007    XFSND to XROUT
S N 021741 161610 000002 000132    XFRCV XFWAK: the answer, kept
T N 000007 072114 000001 063170    XFCLS P3 with the received answer kept: T 1
U N 000002 000126 000001 177406    XFRHD -1 after the close: still the answer's bytes 0-5
V N 000007 000000 000001 000000    XFOPN: P4 = 7
W N 000010 000000 000001 000000    XFOPN: P5 = 10B
X N 177777 072114 000001 063170    XFCLS -1: T 1, A D X as loaded
Y N 000007 072114 177752 063170    XFCLS P4: XEIPN, the -1 closed it
Z N 000007 000000 000001 000000    XFOPN: P6 = 7
[ N 177776 072114 000001 063170    XFCLS -2: T 1, A D X as loaded
\ N 000007 072114 177752 063170    XFCLS P6: XEIPN, the -2 closed it
] N 177777 072114 000001 063170    XFCLS -1 with no port open: T 1
^ N 000000 000000 000001 000000    XFDCT
```

## What this shows

- XFCLS gives T 1 and leaves A, D and X as loaded, for a port and for -1 and -2. D and X are not
  part of the call (guide: `T::XFCLS; A::PORTNO`).
- A port already closed gives T 177752B (XEIPN), A D X as loaded.
- A message queued on the port when it is closed goes with it: the port opened again is empty (O)
  and the answer's element is the first free one at the next XFGET (P gives 161610B).
- A message the program has received stays its current message after the close of its port (U).
- -1 and -2 both close every port the program has open (Y, `\`); with no port open they still give
  T 1 (]). No port here was opened permanent (XFPRM), so the difference between -1 and -2 is not
  seen.
- Every case comes back at P+1.

Not measured: a permanent port; a secure message queued on the port and what "returned to the
sender" does (XROUT's answer was released; this alone does not show whether it went back first);
XFCLS of a port held by another program or of port 0.

Seen on the way: XFRCV on an empty port gave A 7 (as loaded) in case O, where MONXF (B, C) gave A 0
on a port that had never been closed (`xmsg-receive-wake-2026-12-05.md`). What decides A is not
known (ndmonlib BUGS M65).

Built in ndmonlib (`src/handlers/mon_200B_XMSGFunction.c`, `mon_xmsg_close`); the YAML
`200B_XMSGFunction.yaml` carries it in both copies.
