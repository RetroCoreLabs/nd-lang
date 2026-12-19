# A background program in HOLD gets a letter by name on its armed port (lane 2, 2026-12-19)

Why: in sintranx, UE-FUNC-C of the User Environment (a terminal program, not an RT program) arms its port with
XFRCV + XFWAK (040015B), waits in HOLD (104B), and the answer from RT UEXPS reaches that port. ndmonlib stops there:
"104B SuspendProgram: an XMSG message reached the program's woken port while it waited: not measured". The RT-program
case was measured in rt-hold-letter-lane2-2026-12-19.md (XWHO); this is the same with a background program.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, as SYSTEM on the
console. Run with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/XWTB.cmds`.

## The probes

- `tools/image/nd100-probes/XWTB.MAC`: XWHO built as a background program (BRF-LINKER, PROGRAM-FILE PXWTB). A to G
  register *XFWR, H arms port P1 with XFRCV 040015B (nothing there), then MON 317B "RT XWTS'" (A the text, D 1, T 0,
  X 10B, as UE-FUNC-C gives RT UEXPS) and prints C, then HOLD 30 seconds (104B), W when it is back, I XFGST 17B,
  J XFRCV 15B, K XFREA (printed), L XFREL -1.
- `tools/image/nd100-probes/XWTS.MAC`: XWSN loaded as an RT program; it sends one letter by name (XSLET, HI) to
  *XFWR.

Each line: the step, N (P+1) or S (skip), then A D T X after the call.

## What it printed

```
PXWTB
A N 000011 000000 000001 000000          XWTB
...
H N 000011 000000 000000 000000          XFRCV + XFWAK: nothing there
C                                        MON 317B RT XWTS: back at P+1
A N 000012 000000 000001 000000          XWTS (RT, priority 50) runs at once
B N 161616 000000 000001 000000
C N 000277 000016 000001 000000
D N 000001 000000 000001 000012          XFSND 2014B: the letter to *XFWR
E N 000012 000000 000000 000000          XFRCV 15B: nothing
F N 000306 000016 177765 000000
 052525 052525 000000 000000 000000 000000W        <- XWTB's W: back from HOLD
I N 000011 000002 000001 000001          XWTB XFGST 17B: T 1, A P1, D 2, X 1
J N 022526 161616 000002 000016          XFRCV: T 2 (XMROU), 16B bytes
K N 000337 000016 000001 000000          XFREA
 075501 000010 177405 025130 043127 051000 044111       the letter as sent
L N 177777 000000 000001 000000          XFREL -1
@ 000000
G N 177777 000000 177765 000000          XWTS's last line
```

LIST-RT-DESCRIPTION XWTS 40 s later: PASSIVE.

## Read

- The letter by name to the port a background program armed with XFRCV + XFWAK ends its HOLD at once: W comes
  before XWTS has printed its last line, not 30 seconds later. The 104B returns P+1, as for an RT program (XWHO).
- After it the program finds the letter as for an RT program: XFGST 17B T 1, A the port, D 2, X 1; XFRCV T 2.
- Not measured: an ordinary message (XMTNO, from XFSND to the port's magic number or to -1) instead of a letter by
  name; that is what UE-FUNC-C gets from RT UEXPS. Not measured: a background program in HOLD that did not arm its
  port with XFWAK.

## Used by

The 104B HOLD of a terminal program in ndmonlib (with the time-queue work of the architecture lane).
