# 122B ReserveResource, wait flag 0, input part, from an ND-100 program: 0 to 377B (2026-12-23)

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
- 310B (200) gave A 0 here. Probe MONMC (2026-12-11) gave A 177777B for 310B with wait flag 0. The two measurements
  disagree, and why is not known; ndmonlib keeps MONMC's answer for 310B.

Built: ndmonlib (BUGS M2): 362B-377B input, wait flag 0, give A 177777B at P+1.
