# XMSG on lane 2: XFRCV while the task already has a current message (2026-12-06)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probes `tools/image/nd100-probes/MONYE.MAC` and `MONYF.MAC` (the table
interpreter of MONYB). MAC gave no diagnostic for either. Each row: the case letter, N (P+1), then
A D T X after the call (octal); a line that starts with a space is the read buffer.

Why: the 2026-09-02 chat server CHATSV, RT-started in sintranx with ndchat's CHATRT:MODE, stopped after
CHAT-MON's START-TRUNK at "XFRCV on port 1 gave XMSG error -1001" - ndmonlib's stop for an XFRCV made
while the task still had a current message (T 040015B: XFRCV with XFWAK, `XMSG-PL-VALUES-L.INCL`
line 68).

## MONYE

A XFOPN P1, B XFP2M P1, C XFGET 10B, D XFWRI `AA`, E XFSND 14B to P1, F XFGET 10B, G XFWRI `BB`,
H XFSND 14B to P1, I XFRCV 040015B P1, J XFRCV 040015B P1 (I's message still current), K XFREA 2,
L XFREL -1, M XFREA 2, N XFREL -1, O XFRCV 15B P1, P XFREA 2, Q XFREL -1, R XFGET 10B, S XFWRI `AA`,
T XFSND 14B to P1, U XFGET 10B (kept, not sent), V XFRCV 040015B P1 (U's message current), W XFREA 2,
X XFREL -1, Y XFREA 2, Z XFREL -1, `[` XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001644 000001 000000
C N 161610 000000 000001 000000
D N 000277 000002 000001 000000
E N 000001 001644 000001 000007
F N 161613 000000 000001 000000
G N 000300 000002 000001 000000
H N 000002 001644 000001 000007
I N 021644 161610 000001 000002
J N 021644 161613 000001 000002
K N 000301 000002 000001 000000
 041102
L N 177777 000000 000001 000000
M N 000301 000002 177765 000000
 052525
N N 177777 000000 177765 000000
O N 000007 000000 000000 000000
P N 000301 000002 177765 000000
 052525
Q N 177777 000000 177765 000000
R N 161613 000000 000001 000000
S N 000277 000002 000001 000000
T N 000001 001644 000001 000007
U N 161616 000000 000001 000000
V N 021644 161613 000001 000002
W N 000301 000002 000001 000000
 040501
X N 177777 000000 000001 000000
Y N 000301 000002 177765 000000
 052525
Z N 177777 000000 177765 000000
[ N 000000 000000 000001 000000
```

## MONYF

The same A to J, then K XFSCM to I's message (A its id 161610B, D P1), L XFREA 2, M XFREL -1,
N XFREA 2, O XFREL -1, P XFGET 10B, Q XFREL -1, R XFDCT.

```
A N 000007 000000 000001 000000
B N 000144 001604 000001 000000
C N 161610 000000 000001 000000
D N 000277 000002 000001 000000
E N 000001 001604 000001 000007
F N 161613 000000 000001 000000
G N 000300 000002 000001 000000
H N 000002 001604 000001 000007
I N 021604 161610 000001 000002
J N 021604 161613 000001 000002
K N 161610 000007 000001 000000
L N 000301 000002 000001 000000
 040501
M N 177777 000000 000001 000000
N N 000301 000002 177765 000000
 052525
O N 177777 000000 177765 000000
P N 161610 000000 000001 000000
Q N 177777 000000 000001 000000
R N 000000 000000 000001 000000
@LOGOUT
```

## What it shows

- XFRCV with a current message is answered as without one: the next queued message is received
  (MONYE J: T 1 XMTNO, D 161613B the second element, X 2) and becomes current (K reads `BB`).
- The message that was current is not queued again (MONYE O: XFRCV finds nothing, T 0) and is
  still the task's: XFSCM to it is taken (MONYF K: T 1) and XFREA reads `AA` (L); released, its
  element is the next XFGET's (MONYF P: 161610B).
- With a message of the task's own XFGET current (MONYE U, 161616B), XFRCV makes the received
  message current the same way (V, W reads `AA`). Whether U's message is still the task's
  afterwards was not checked.
- After XFREL -1 of the current message no message is current (MONYE M, Y: XFREA gives T 177765B,
  XENDM).

Built in ndmonlib (`src/support/mon_xmsg.c` mon_xmsg_receive), test `xmsg`
(test_receive_with_current: 9 checks failed before).
