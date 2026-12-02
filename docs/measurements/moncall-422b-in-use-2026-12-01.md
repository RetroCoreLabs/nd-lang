# 422B GetScratchSegment on a segment already in use (2026-12-01)

Who and where: the nd-lang session, on lane 2 (SINTRAN III VSX/500 L on nd100x with its ND-5000, private image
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

Why COBOL-85-K01 asks for segment 2 a second time is not known. The PROMAN messages ("Nucleus not
started" / "Error in Nucleus initialisation") came from the lane-2 machine's CPU setting, not from
COBOL (`lane2-nucleus-2026-12-01.md`). COBOL-85-K01 on lane 2 with the floppy's DESC (strings
rewritten to `(PACK-ONE:LANE2)`): `ND COBOL-85-K01` gave NO SUCH FILE NAME while the DESC's directory
string at byte 4000B had no apostrophe; with one added, `ND COBOL-85-K01` printed nothing in 180 s.
How COBOL-85-K01 is installed (the floppy has no install script; NDInsight
`Installation/Software/ND-210177/ND-210177K01/README.md`) is not known.
