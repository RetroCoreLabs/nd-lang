# 122B ReserveResource, wait flag 0, input part, from an ND-100 program: 0 to 3377B (2026-12-23)

Who and where: MON lane low (an AI session), lane 2 = SINTRAN III VSX/500 L on nd100x, its own pack copy, user
SYSTEM on terminal 1, `tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01. No real ND
hardware was used. Two runs, each on a fresh pack copy, one machine at a time.

Probe: `tools/image/nd100-probes/M122W.MAC`. A = the address of a list of the addresses of DEV, IOP (0, input
part) and WF (0, wait if reserved). For each number: CR LF, the number, N (back at P+1) or S (skip return), A.
A number that came back with A 0 is given back at once with 123B (list of the addresses of DEV and IOP). The
file in the repository is the second run's (start 236B); the first run was the same program started at 0.

## Results

| Numbers (octal) | Answer |
|---|---|
| 1-3, 7, 17, 44-47, 52-77, 200-235 | N, A 0 (reserved, given back with 123B) |
| 0, 4-6, 10-16, 20-43, 50, 51, 100-177, 236-275 | N, A 177777B, at once |
| 276 | no return, in both runs: nothing more was printed until the run's time limit typed ESCAPE (run 2: 1200 s, `USER BREAK AT 4B`) |

Run 1 started at 0 and printed every number up to 275B, then nothing more for 276B. Run 2 started at 236B and
stopped at 276B in the same way. The two runs agree on 236B to 276B.

In both runs, after 275B, the terminal also printed three messages, in time order: ERROR 1010B:25B "Nucleus not
started", FATAL 1050B:16B "Error in Nucleus initialisation", INFO 1050B:46B "Server stopped", all from
PROMAN.113127B. Whether these have anything to do with 122B is not known.

## What it shows

- The reserved numbers are exactly those of ndmonlib's input list (`reserve_input` in
  `mon_122B_ReserveResource.c`, decimal 1-3, 7, 15, 36-39, 42-63, 128-157). The list was measured with wait flag 1
  from the ND-500 (MC28).
- Every other number up to 275B came back at once with A 177777B, as with wait flag 1. So wait flag 0 does not
  wait on a number that SINTRAN III gives -1 for at once.
- 276B is decimal 190. 140B (probe GTNU) found 190 input held by one of the system's RT programs. The program
  waiting there fits the manual's "0 = wait if reserved". That it waits for that holder is an inference: NOT
  VALIDATED.
- 277B to 377B were not reached.

Built: ndmonlib (BUGS M2): wait flag 0, input part, a number up to 275B that is not on the list gives A 177777B at
P+1. 276B and higher, and the output part, still stop by name.

## 277B to 377B (probe M122X, the same day)

`tools/image/nd100-probes/M122X.MAC` is M122W started at 277B. One run, fresh pack copy, SYSTEM on terminal 1. It
ended normally (E, then @).

| Numbers (octal) | Answer |
|---|---|
| 277-361 | N, A 0 (reserved, given back with 123B) |
| 362-377 | N, A 177777B, at once |

- 277B-361B (decimal 191-241) are the list's.
- 373B-376B (decimal 251-254) are on the ND-500 list (MC28, wait flag 1) but gave A 177777B here, as 377B (255) did
  before (probe MONMC). Why the ND-100 program gets 177777B for them is not known.
- 310B (200) gave A 0 here. Probe MONMC (2026-12-11) gave A 177777B for 310B with wait flag 0; see the next
  section for why.

Built: ndmonlib (BUGS M2): 362B-377B input, wait flag 0, give A 177777B at P+1.

## 310B and MONMC (the same day)

MONMC.MAC (`moncall-151b-122b-343b-nd100-2026-12-11.md`, run through `lane2-commands.sh` with `MCF2.cmds`) uses
`IOF` as a label, and IOF is a MAC mnemonic. Assembled on lane 2 today with `lane2-nd100.sh`, unchanged since
2026-12-11, it gives 2 diagnostics: `ILL. MNEMONIC IOF` at 000151 and `RANGE EXCEEDED` at 000042.
`lane2-commands.sh` did not check the diagnostics count, so the 2026-12-11 run went on with the program as MAC made
it. What its 122B and 123B lists then held is not known (NOT VALIDATED).

Two runs, `lane2-nd100.sh`, SYSTEM on terminal 1, fresh pack copies:

- `M310A.MAC` (M122W for 310B alone): `310 N 0`.
- `MONMG.MAC` (MONMC with the label renamed IOP; 0 diagnostics):

| Case | Call | MONMC (void) | MONMG |
|---|---|---|---|
| A | 151B `DUMMY'` | 012071B | 012071B |
| B | 151B `PACT0'` | 177777B | 177777B |
| C | 151B `DMASRV'` | 014773B | 014773B |
| D | 151B `MONMC'` | 015123B (RT-loaded first in MCF2) | 177777B (not RT-loaded here) |
| E | 151B `BAK01'` | 023337B | 023337B |
| F, G, H | 151B `NOSUCH'`, `dummy'`, `DUMMYXY` | 177777B | 177777B |
| I | 122B 377B input, wait flag 0 | 177777B | 177777B |
| J | 122B 310B input, wait flag 0 | 177777B | 0 |
| K | 122B 377B input, wait flag 1 | 177777B | 177777B |
| L | 123B 377B input | 177777B | 0 |
| M | 123B 310B input | 177777B | 0 |

All at P+1. The 151B rows A to H agree, apart from D, where MONMG's set-up did not RT-load the program first, so
the 2026-12-11 row D was not compared. The 122B and 123B rows J, L and M differ.

Built: ndmonlib (BUGS M2): 310B input with wait flag 0 takes the list's path (A 0). From now on `lane2-commands.sh` stops
a run when MAC reports diagnostics (exit 3), as `lane2-nd100.sh` already did.

## 400B to 777B (probe M122Y, the same day)

`tools/image/nd100-probes/M122Y.MAC` is M122W started at 400B and stopped after 777B. One run, fresh pack copy, SYSTEM
on terminal 1, `lane2-nd100.sh` (0 MAC diagnostics). It ended normally (E, then @).

| Numbers (octal) | Answer |
|---|---|
| 400-420, 440-443, 450-470, 515, 516, 520, 526, 530, 540-543, 700, 701 | N, A 0 (reserved, given back with 123B) |
| every other number 421-777 | N, A 177777B, at once |

The ND-500 list (MC28, wait flag 1, `reserve_input` in ndmonlib) also has 500B, 501B, 503B-507B, 517B, 521B, 527B,
532B-537B, 544B-553B, 561B, 562B and 600B-602B as reserved; the ND-100 program got A 177777B for them, as for 373B-377B.
Why the two lists differ is not known. A script checked the table built into ndmonlib (`nd100_wait0_input`) against
the four runs of this page: it is the same set of reserved numbers, and every number 0 to 777B was measured but 276B.

Built: ndmonlib (BUGS M2): 0 to 777B with wait flag 0, input part, from an ND-100 program, are answered from the
measured set; above 777B only the measured numbers are.

## 1000B to 3377B (probe M122Z, the same day)

`tools/image/nd100-probes/M122Z.MAC` is M122Y started at 1000B and stopped after 3377B. One run, fresh pack copy,
SYSTEM on terminal 1, 0 MAC diagnostics, all 1280 numbers printed, ended normally (E, then @).

| Numbers (octal) | Answer |
|---|---|
| 1000-1006, 1040-1052, 1116, 1146, 1157, 1200, 1206, 1211, 1213, 1223, 1272, 1273, 1305, 1306, 1342, 1374, 1400-1411, 1540, 1560, 1730, 2120, 2226-2231, 3200 | N, A 0 (reserved, given back with 123B) |
| every other number 1000-3377 | N, A 177777B, at once |

Why the sweep stops at 3377B: the number lookup LOGPH (L07 carve, 010403) takes groups up to 37B, so the highest
number SINTRAN accepts is 3777B. Groups 34B to 37B are generated empty, so 3400B to 3777B read the words after the
table; 3403B reserves an RT description and its release stops the machine
(`moncalls-122b-rootcause-2026-11-30.md`, section 2). Those numbers are not swept.

The script check of the five runs of this page: no number answered both ways, and every number 0 to 3377B was measured
but 276B. ndmonlib answers 0 to 3377B from this set; 3400B and up stops by name.

## 276B (probe M276A, 2026-12-24)

`tools/image/nd100-probes/M276A.MAC`: 122B on 276B (190), input part, first with wait flag 1, then with wait flag 0.
One run, SYSTEM on terminal 1, `lane2-nd100.sh` with RUN_TIMEOUT=120 (0 MAC diagnostics). What it printed:

    A N 177777
    B
    USER BREAK AT      15B

Wait flag 1: P+1, A 177777B at once. Wait flag 0: the call did not come back in 120 s; the run then typed ESCAPE and
the program ended with USER BREAK AT 15B, the call's return address (the program is loaded at 0). Between the B and
the USER BREAK, terminal 1 (the console) showed three PROMAN messages (Nucleus not started, Error in Nucleus
initialisation, Server stopped); whether they have anything to do with the call is not known.

140B (probe GTNU) shows 276B input held by one of the system's RT programs; nothing in this run gave it back, so the
wait has no end but the ESCAPE. ndmonlib (BUGS M2): wait flag 0 on 276B waits with no limit until the run is stopped.

## Output part, wait flag 0, 0 to 377B (probes M122O and M122P, 2026-12-24)

`tools/image/nd100-probes/M122O.MAC` is M122W with the part set to 1 (output) and the start at 0; `M122P.MAC` is
M122O started at 372B. One run each, fresh pack copy, SYSTEM on terminal 1, both assembled with 0 diagnostics.

| Numbers (octal) | Answer |
|---|---|
| 1-3, 7, 17, 44-47, 52-77, 200-235, 276, 277 | N, A 0 (reserved, given back with 123B) |
| 0, 4-6, 10-16, 20-43, 50, 51, 100-177, 236-275, 300-377 | N, A 177777B, at once |

- The reserved numbers are the input part's up to 275B (M122W), plus 276B and 277B. 276B output was reserved at
  once, where 276B input waits (M122W, M276A).
- 300B-361B, reserved in the input part (M122X), gave A 177777B in the output part.
- M122O came back to @ after the line for 371B, with no E printed and no message. M122P, started at 372B, printed
  372B-377B (A 177777B) and E. Why M122O ended after 371B is not known.

Built: ndmonlib (BUGS M2): wait flag 0, output part, 0 to 377B, from an ND-100 program, answered from this table.
Above 377B, and a reserved number that another program holds, still stop by name.
