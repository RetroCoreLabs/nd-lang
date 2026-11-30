# 422B GetScratchSegment on a segment already in use (2026-12-01)

Who and where: Claude, on lane 2 (SINTRAN III VSX/500 L on nd100x with its ND-5000, private image
copy, `tools/image/lane2-probes.sh`). No real ND hardware.

## Why

COBOL-85-K01 in nd500x asks 422B for segment 2 (764000 bytes) at start, then for segment 2 again
(454000 bytes) after COMPILE, and stopped with ILLEGAL SEGMENT (nd500x gave 371B).

## Probe G42D (PLANC-500 G): four 422B calls in one program

| call | size | segment asked | K | ERRCODE | RetLogSegmentNo (preset 123456B) |
|---|---|---|---|---|---|
| 1 | 764000 | 2 | 0 | 0 | 2 |
| 2 | 454000 | 2 | 1 | 174B | 123456B (not written) |
| 3 | 1000 | 2 | 1 | 174B | 123456B (not written) |
| 4 | 454000 | 0 | 0 | 0 | 0 |

## What changed

nd500x 07475cb: 422B on a used segment gives 174B and writes nothing. COBOL-85-K01 now prints
ILLEGAL PARAMETER at the same place. 412B in the same case is not measured and is unchanged.

## Open

Why COBOL-85-K01 asks for segment 2 a second time is not known. On lane 2 the COBOL run did not get
that far: PROMAN reported "Nucleus not started" / "Error in Nucleus initialisation" at start.
