# A background program in HOLD gets an ordinary answer on its armed port (lane 2, 2026-12-19)

Why: in sintranx, UE-FUNC-C of the User Environment (a terminal program) sends a letter by name to *UEXPM, arms its
port with XFRCV + XFWAK (040015B) and waits in HOLD (104B); RT UEXPS answers with XFSND to -1, an ordinary message
(XMTNO). ndmonlib stops there: "104B SuspendProgram: an XMSG message reached the program's woken port while it
waited: not measured". The letter-by-name case for a background program is in bg-hold-letter-lane2-2026-12-19.md.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, as SYSTEM on the
console. Run with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/XWTM.cmds`.

## The probes

- `tools/image/nd100-probes/XWTM.MAC`, a background program, in UE-FUNC-C's order: A XFOPN P1, B XFGET 24B, C XFWRI the
  letter (XSLET with HI to *XFWR, 16B bytes), D XFSND 2014B X P1, E XFRCV 040015B A P1 (XFWAK), HOLD 30 seconds (104B),
  W when it is back, then XFGST 17B, XFRCV 15B, XFREA (printed), XFREL -1.
- `tools/image/nd100-probes/XWRP.MAC` (rt-answer-letter-lane2-2026-12-19.md), an RT program in HOLD on *XFWR: it reads
  the letter and answers it with XFSND 14B to -1.

Each line: the step, N (P+1) or S (skip), then A D T X after the call. XWTM's second table is labelled from F on.

## Run 1: XWRP at priority 50 - the answer came before the port was armed

XWRP ran as soon as the letter arrived and answered before XWTM's XFSND had printed. XWTM's E (XFRCV 040015B) then
returned the answer at once (T 1, X 16B), and the HOLD after it ran its full 30 seconds (XWRP's LAST STARTED 34 s when
the @ came back). XFGST then gave T 0 and XFRCV T 0; XFREA read the answer (the current message).

## Run 2: XWRP at priority 5 (XWTM.cmds as committed) - the UE order

```
PXWTM
A N 000012 000000 000001 000000
B N 161616 000000 000001 000000
C N 000504 000016 000001 000000
D N 000001 000000 000001 000012          XFSND 2014B: the letter to *XFWR
E N 000012 000000 000000 000000          XFRCV 040015B: nothing there, armed; then HOLD
W                                        XWRP back from its HOLD (the letter)
I N 000011 000002 000001 000001          XWRP XFGST
J N 022401 161616 000002 000016          XWRP XFRCV: the letter
K N 000336 000016 000001 000000          XWRP XFREA
 075501 000010 177W                      <- XWTM's W: back from HOLD
F N 000012 000001 000001 000001          XWTM XFGST 17B: T 1, A P1, D 1, X 1
G N 022310 161616 000001 000016          XWTM XFRCV 15B: T 1 (XMTNO), A D XWRP's port, X 16B
H N 000336 000016 000001 000000          XFREA
 075501 000010 177405 025130 043127 051000 044111      the answer: the letter's bytes
I N 177777 000000 000001 000000          XFREL -1
@405 025130 043127 051000 044111          (the rest of XWRP's output)
L N 000001 177777 000001 000011          XWRP XFSND 14B to -1: A 1
M N 177777 000000 177765 000000          XWRP XFREL -1
```

LIST-RT-DESCRIPTION XWRP 2 s later: PASSIVE, LAST STARTED 6 SECS - the whole exchange took seconds, not the 30 s
of XWTM's HOLD.

## Read

- An ordinary message (XMTNO, here from XFSND to -1) to the port a background program armed with XFRCV + XFWAK ends
  its HOLD at once. 104B returns P+1 (W is printed).
- XFGST 17B after it: T 1, A the port, D 1, X 1 (D 2 for a letter by name, bg-hold-letter-lane2-2026-12-19.md).
  XFRCV: T 1 (XMTNO), A D the sender's magic number, X the length.
- A message that is already there when the port is armed is returned by that XFRCV (T 1), and does not end a later
  HOLD (run 1).
- XWRP's lines L and M print after XWTM's: the background program ran as soon as the message reached its port. That
  the RT program's output was still in its terminal buffer is NOT VALIDATED.

## Used by

The 104B HOLD of a terminal program in ndmonlib: the XMSG side cuts the HOLD of the program that armed the port
(mon_timeq_cut_hold, the architecture lane's time queue).
