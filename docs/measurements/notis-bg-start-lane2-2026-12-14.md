# NOTIS-BG started on SINTRAN III L, and where sintranx stops (2026-12-14)

Why: after the NOTIS load files ran in sintranx (round 23), NOTIS-BG and NOTIS-DRAW-B stopped with
"page fault at P=032371B, address 002000B" (DRAW-B at P=143740B).

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, run by Claude with `tools/image/lane2-commands.sh`,
command file `lane2-commands/NBG.cmds`, ND_WORK_USER=SYSTEM. The base was a private copy of `ND5000.IMG` with user
NOTIS added (ndtool --useradd) and the sintranx test root's (NOTIS)BG-UI0-EN-C04, BG-UI1-EN-C04, BG-UI2-EN-C04:PROG
and BG-148-EN-C04:NDPF put there.

## 1. Lane 2

- DUMP-PROGRAM-REENTRANT NOTIS-BG (NOTIS)BG-UI0-EN-C BGEN0C and LOAD-REENTRANT-SEGMENT of BG-UI1 and BG-UI2 each
  printed an empty line and `@`. Segments 132B, 133B and 134B, with 120, 57 and 60 pages, LOGAD 100B, FLAG 121B,
  SGSTA 160000B (ndtool --segments). sintranx made the same, numbered 134B-136B.
- `NOTIS-BG`: `Terminal type 000 is unknown.`, the list of types, `What is your terminal type?`. Answered `93`: it
  drew its menu: `Cannot find the BG-PRINTERS file on your user or on user SYSTEM`,
  `BG: Create  Work-area  Archive  Services`, then `BG: Create/Chart-description:    Line  Column  Bar  Pie  Text`.
  No USER-ENVIRONMENT user or subsystem was on that pack.

## 2. sintranx (build-20261214-0058, MON log)

The window's terminal type is 93, so no question. The program's first 323B is its own segment over (0, 77B) and
(110B, 60B), clear flag 1. Call page 101B, data address 002000B, is in neither area. ndmonlib marks such a page
"not in memory" (BUGS M139). Call #96, 117B of file 100B into 002000B, answers 22B, and the program stops on the
page fault at 002000B.

Open: what SINTRAN gives in such a page (the probes MONSV, MONSW and MONSX read words no one wrote there), and
what file 100B's read gets on lane 2. ndmonlib BUGS M139.
