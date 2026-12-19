# RT of an RT program that waits in HOLD (lane 2, 2026-12-19)

Why: in sintranx, UE-FUNC-C START (after the terminal type) gives the command `RT UEXPS` with CallCommand (70B) while
RT UEXPS waits in HOLD (104B, the time 30 and the unit 2). ndmonlib stopped there: `RT of an RT program that runs
(not measured)`.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, as SYSTEM on the
console. Run with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/RTWT.cmds`.

## The probe

`tools/image/nd100-probes/RTWT.MAC`, loaded with RT-LOADER as RTWT (segment 135B, ring 2, priority 50B). It writes
`W`, calls HOLD (104B) with A the address of a list of the addresses of 36B (30) and 2 (the unit), as UEXPS does,
then writes `E` and a new line and ends with MON 0.

## What it printed

```
@RT RTWT
@W
@LIST-RT-DESCRIPTION RTWT          (3 seconds later)
IN TIME QUEUE, TIME LEFT:    24 SECS
PASSIVE    ........  ......  RTWT  ....
   P      X      T      A      D      L      S      B
 000004 000000 000001 000010 000000 000002 000000 000000
@RT RTWT
@E
@LIST-RT-DESCRIPTION RTWT          (3 seconds later)
PASSIVE    ........  ......  ....  ....
START ADDRESS:      0B   LAST STARTED:     6 SECS
 000010 000000 000001 000012 000000 000027 000000 000000
```

Two more LIST-RT-DESCRIPTION, 40 and 80 seconds later, gave the same: LAST STARTED went on from the first start, no
second `W`.

## Read

- While the program waits in HOLD, LIST-RT-DESCRIPTION shows it in the time queue with the time left, P the word
  after the MON 104B.
- RT of it then gives no message. The wait ends at once: the program goes on after its 104B (`E` written at once,
  not after 30 seconds) and ends; P 000010 is after its MON 0.
- It is not started a second time: `W` once, and LAST STARTED counts from the first RT.
- Not measured: RT of an RT program that is running (not waiting), or that waits in another call (a 200B XMSG
  receive with wait, an input); RT given with 70B from a program instead of typed.

## Used by

The sintranx stop at UE-FUNC-C's `RT UEXPS` (to be built in ndmonlib, test first).
