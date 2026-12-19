# A letter by name to an RT program in HOLD whose port is armed with XFRCV + XFWAK (lane 2, 2026-12-19)

Why: in sintranx, RT UEXPS of the User Environment holds the name `*UEXPM`, arms its port with XFRCV + XFWAK
(040015B, nothing there), then waits in HOLD (104B, 30 seconds). UE-FUNC-C START then sends it a secure XSLET by name.
ndmonlib stopped there (a letter to a port an RT program armed with XFRCV: not measured).

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, as SYSTEM on the
console. Run with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/XWHO.cmds`.

## The probes

- `tools/image/nd100-probes/XWHO.MAC`, an RT program (segment 135B, ring 2, priority 50B), made from XWRT: A XFOPN
  P1, B XFGET 24B, C XFWRI XSNAM *XFWR, D XFSND 2014B, E XFRCV 100015B (XROUT's answer), F XFREA, G XFREL -1, H XFRCV
  040015B A P1 (nothing there); then HOLD 30 seconds (104B); W when it comes back; I XFGST 17B, J XFRCV 15B P1, K
  XFREA, L XFREL -1, MON 0. Each line: the step, N (P+1) or S (skip), then A D T X after the call.
- `XWSN` (unchanged, a background program): one XSLET with HI to *XFWR, then a no-wait XFRCV to see if it came back.

## What it printed

```
@RT XWHO
A N 000011 000000 000001 000000          XFOPN: P1 = 11B
...
H N 000011 000000 000000 000000          XFRCV + XFWAK: T 0, nothing there
@LIST-RT-DESCRIPTION XWHO                (5 seconds after RT)
IN TIME QUEUE, TIME LEFT:    23 SECS
PASSIVE    ........  ......  RTWT  ....
@PXWSN
...
E N 000012 000000 000000 000000          XWSN: nothing came back to it
...
@W                                       at once after XWSN, not after 30 seconds
I N 000011 000002 000001 000001          XFGST 17B: T 1, A P1, D 2, X 1
J N 022445 161616 000002 000016          XFRCV: T 2 (XMROU), X 16B bytes
K N 000336 000016 000001 000000
 075501 000010 177405 025130 043127 051000 044111     the letter as XWSN sent it
L N 177777 000000 000001 000000
@LIST-RT-DESCRIPTION XWHO                (2 and 42 seconds later)
PASSIVE    ........  ......  ....  ....
START ADDRESS:      0B   LAST STARTED:     5 SECS   (47 SECS the second time)
```

## Read

- While it holds with its port armed, LIST-RT-DESCRIPTION shows it in the time queue with the time left, and RTWT in
  the state line.
- The letter by name ends the HOLD at once: the program goes on after its 104B. The letter waits in its port.
- No REPEAT, and it is not started again (LAST STARTED counts from the one RT).
- The sender gets nothing back.
- Not measured: the same while the program runs and is not in HOLD; a port armed with XFRRH or XFPST + XFWAK; a
  letter sent straight to the port, not by name.

## Used by

ndmonlib `mon_xmsg.c` (mon_xmsg_route_deliver: such a letter ends the HOLD with `mon_rt_cut_hold`, as RT of the
program does) and test `test_calling` (XWHO).
