# An RT program answers a letter it got by name with XFSND to -1 (lane 2, 2026-12-19)

Why: in sintranx, RT UEXPS of the User Environment reads UE-FUNC-C's letter to `*UEXPM` and answers it with XFSND
T 14B, A -1, D -1, X its port. ndmonlib stopped there: XFSND to -1 of a message of type 2 (XMROU, a letter received
by name) was not measured.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, as SYSTEM on the
console. Run with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/XWRP.cmds`.

## The probes

- `tools/image/nd100-probes/XWRP.MAC`: XWHO (rt-hold-letter-lane2-2026-12-19.md), with one step after K (XFREA of the
  letter): M XFSND 14B A -1 D -1 X P1; then L XFREL -1, MON 0.
- `tools/image/nd100-probes/XWSR.MAC`: XWSN, but its XFRCV after the XSLET waits (100015B) and then prints what came.

Each line: the step, N (P+1) or S (skip), then A D T X after the call.

## What it printed

The two programs write on the same console, so their lines are interleaved; taken apart:

```
XWRP (RT):
H N 000011 000000 000000 000000          XFRCV + XFWAK, nothing there; then HOLD
I N 000011 000002 000001 000001          (after XWSR's letter) XFGST 17B
J N 022455 161616 000002 000016          XFRCV: T 2 (XMROU), 16B bytes
K N 000336 000016 000001 000000          XFREA
 075501 000010 177405 025130 043127 051000 044111
L N 000001 177777 000001 000011          XFSND 14B A -1 D -1 X P1: A 1, D -1, T 1, X P1
M N 177777 000000 177765 000000          XFREL -1: T 177765B, no current message

XWSR (background):
D N 000001 000000 000001 000012          XFSND 2014B, the XSLET to *XFWR
E N 022304 161616 000001 000016          XFRCV 100015B: T 1 (XMTNO), A D the answering port's magic, X 16B
F N 000306 000016 000001 000000          XFREA
 075501 000010 177405 025130 043127 051000 044111     its own letter, as sent
G N 177777 000000 000001 000000          XFREL -1
```

(The table labels the new XFSND row L and the XFREL row M: they are printed in table order.)

LIST-RT-DESCRIPTION XWRP afterwards: PASSIVE, LAST STARTED from the one RT, no REPEAT.

## Read

- XFSND to -1 of a letter received by name: T 1, A 1, D and X as loaded. It goes to the port that sent the letter to
  XROUT (not to XROUT), and arrives there as an ordinary message (XMTNO, XFRCV T 1), A D the answering port's magic
  number, the bytes as they were.
- After it the sender has no current message (XFREL -1 gave T 177765B).
- Not measured: the same with XFSEC or other options; the answer to a letter whose sender has closed its port.

## Used by

ndmonlib `mon_xmsg.c` (mon_xmsg_reply_magic takes a received XMROU letter's sender) and test `test_calling` (XWRP).
