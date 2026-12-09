# XMSG at a program's end: a letter to XROUT whose answer is never read (2026-12-09)

Measured 2026-12-09 by an AI session in WSL; no real ND hardware. "Lane 2" is SINTRAN III VSX/500 L on the
nd100x emulator (private copies of the pack made by `lane2-nd100.sh` and `lane2-commands.sh`), not a real
machine. The question: what SINTRAN does with a program's XMSG resources - its ports, its buffers, a letter it
sent to XROUT whose answer it has not read - when the program ends, and whether the next program can use XROUT.
It answers ndmonlib BUGS M107 (`xrout-held-letter-2026-12-09.md` section 1).

Navigation: [1 Why ndmonlib held the letter](#1-why-ndmonlib-held-the-letter) | [2 Lane 2](#2-lane-2-probes-monzj-and-monzi) |
[3 Other sources](#3-other-sources) | [4 What was changed](#4-what-was-changed) | [5 Before and after](#5-before-and-after) |
[6 Not measured](#6-not-measured)

## 1. Why ndmonlib held the letter

ndmonlib c7a50f7 (2026-12-04) made XROUT an XMSG task of its own that takes one letter at a time
(`mon_xmsg_route_take` refuses a new letter while XROUT has a current one). When `mon_xrout_serve` meets a
service or case that is not measured it stops by name and leaves the letter as XROUT's current message
(`mon_xmsg.h`: "the letter is left with XROUT"). That protects two things: XROUT never gives a made-up answer,
and the stop leaves the state as it was. Nothing released the letter later: `mon_xmsg_task_end` freed the
program's own messages and ports, but the letter belonged to XROUT's task. So after one stop every later XROUT
letter in the same sintranx stopped with `XROUT: still holds a letter it could not answer`.

## 2. Lane 2: probes MONZJ and MONZI

`tools/image/nd100-probes/MONZJ.MAC`: A XFOPN, B XFGET 2000B, C XFWRI the XSGNI letter `00 45 00 00`, D XFSND
023014B (XFSEC + XFROU + XFRRO, A 0) to the local XROUT; then it prints `W` and waits in MON 1 for a character.
ESCAPE ends it there; any other character goes on to MON 0. XROUT's answer is never read.
`MONZI.MAC` (from `xrout-held-letter-2026-12-09.md`): XFOPN, XFGET 2000B, three exchanges with XROUT, each read
back.

Both assembled with the pack's FMAC-1408D and linked with BRF-LINKER-C01 by `lane2-nd100.sh` (0 diagnostics),
then run as SYSTEM with `lane2-commands.sh` and `tools/image/lane2-commands/XRE1.cmds`: PMONZJ, `Q` (MON 0),
PMONZI, PMONZJ, ESCAPE, PMONZI, PMONZI. No XMSG set-up before them.

Registers after each call (octal; A D T X):

| Run | XFOPN A (port) | XFGET A (element) | XFSND | End |
|---|---|---|---|---|
| PMONZJ 1 | 000011 | 161616 | `D N 000001 000004 000001 000011` | `Q`, MON 0, back at `@` |
| PMONZI after it | 000011 | 161616 | answers read: XSGNI `00 00 00 04 01 02 00 00`, XSGIN `00 02 00 00` twice | MON 0 |
| PMONZJ 2 | 000011 | 161616 | the same | ESCAPE: `USER BREAK AT 44B`, `@` |
| PMONZI after it | 000011 | 161616 | the same answers | MON 0 |
| PMONZI again | 000011 | 161616 | the same answers | MON 0 |

Every call gave P+1 (N). So when a program ends, by MON 0 or by ESCAPE, with XROUT's answer unread:

- its port is free again: the next program's XFOPN got the same port, 11B;
- the element of the letter (XROUT answers in the same element, MONXE) is free again: the next XFGET got
  161616B;
- XROUT answers the next program as usual (the same bytes as in `xrout-held-letter-2026-12-09.md` run A).

XROUT on lane 2 answers at once: the answer was on the sender's port at its next call (MONXE,
`xmsg-xroute-letter-2026-12-04.md`), so at the program's end it sits on the port unread, and a port's close
frees what is queued on it (probe MONXJ case M, cited in ndmonlib's `mon_xmsg_close`). A letter XROUT has not answered
when its sender ends cannot be made on lane 2, because real XROUT answers every letter.

## 3. Other sources

- RetroIO's C# kernel (`RetroIO.Protocols.Xmsg.Api` `XmsgKernel.Disconnect`, XFDCT): closes all the task's ports,
  drops every buffer and both allocation pools, clears the task's current message, citing the COSMOS
  Programmer Guide 3.1.2 ("releases every XMSG resource the task holds"). It has no XROUT task holding a
  letter, so it says nothing about that case.
- The L-VSX-500 carve and the NDInsight XMSG documents were searched for XMSG release at a program's end;
  nothing more specific than the above was found. The carve's XMSG release code was not read for this.

## 4. What was changed

ndmonlib 7f37f28: `mon_xmsg_task_end` first frees the letters the ending task sent to XROUT that XROUT has not
answered - its current letter after a stop by name, and any queued behind it, when they came from an open
port of that task - then the task's messages and ports as before. This is the same end state as lane 2's:
the answer an ended program never read is gone. XROUT still takes one letter at a time and still stops by
name while the program runs; c7a50f7's rule is kept, and the stop ends the program. What the refused service
would have done besides answering is not done; the stop names the service.

Test `test_xmsg` `test_xrout_program_end`: the lane-2 case (answered, never read, the program ends; the next
program gets the same port and element) passed before the change; the stop-by-name case failed 4 checks
before the change and 0 after. ctest 44 of 44 (terminal_types and rt_brf_real skipped as before). CI on
7f37f28: Tests, Documentation site, MON book, YAML copies equal all passed. The MON catalogue and status, made
from the commit's tree, did not change. No YAML changed.

## 5. Before and after

sintranx 07c7c05, `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=<a temporary folder>` (with the Windows folders taken out of PATH),
`src/tests/test_console_sweep.py programs --jobs 1 --only "OEC-MAIN-A00|VISI-SERVER-A04|VISI-SERVER-A05"`,
headless, one sintranx on a copy of the test root (the script makes the copy and picks a free MCP port itself).

| Program | Before (ndmonlib 8a71f6b, `xrout-held-letter-2026-12-09.md` section 6) | After (ndmonlib 7f37f28) |
|---|---|---|
| OEC-MAIN-A00 | stops at XSCRS OECCLIENT | shows its screen; stops at `XROUT: XSCRS OECCLIENT without parameter 2 and parameter 3 = 1: not measured` (the same stop) |
| VISI-SERVER-A04 | `XROUT: still holds a letter it could not answer` | `XROUT: XSCRS *VISSERVER without parameter 2 and parameter 3 = 1: not measured` (its own letter) |
| VISI-SERVER-A05 | `XROUT: still holds a letter it could not answer` | the same as A04 |

So the two VISI servers now reach their own XROUT letter instead of the one OEC-MAIN-A00 left behind. The "before"
column is the earlier session's run; it was not run again here, since that needs the old ndmonlib.

## 6. Not measured

- ABORT from another terminal, and the end of an RT program (only MON 0 and ESCAPE of a background program
  were run).
- A program that ends while XROUT still has letters from it queued: real XROUT answers each at once, so this
  cannot happen on lane 2; ndmonlib frees them as it frees the one XROUT holds.
