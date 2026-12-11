# 64B, 2B and 22B: what D holds after the call, from an ND-100 program (2026-12-11)

Probes `tools/image/nd100-probes/MONUA.MAC` and `MONUB.MAC`, run with `tools/image/lane2-nd100.sh`
(SINTRAN III VSX/500 L on nd100x, the base pack ND5000.IMG, the real FMAC-1408D and BRF-LINKER-C01,
user SYSTEM). The same PMONUA:PROG and PMONUB:PROG were then run in nd100x --shell (nd100x f3d8c47,
ndmonlib 7477650). ndmonlib BUGS M10.

The question came from MONTF (`moncall-2b-22b-devices-above-177b-2026-12-11.md`): there D read
041504B after a 2B that failed, where MONPC had shown that 64B leaves the code in D.

## MONUA: 64B with different D values

MON 64 with A the code, T 1234B, X 4321B, D as listed. Every case came back at P+1 and printed the
text of the code. A D T X after the call:

| Case | D before | A | SINTRAN III | nd100x --shell |
|---|---|---|---|---|
| 01 | 123456B | 056B | 056 056 1234 4321 | the same |
| 02 | 123456B | 240B | 240 240 1234 4321 | the same |
| 03 | 123456B | 123B | 123 123 1234 4321 | the same |
| 04 | 123456B | 5 | 5 5 1234 4321 | the same |
| 05 | 041504B | 240B | 240 240 1234 4321 | the same |
| 06 | 041504B | 056B | 056 056 1234 4321 | the same |
| 07 | 0 | 240B | 240 240 1234 4321 | the same |

64B leaves the code in D whatever D held. The texts were equal on both.

## MONUB: 22B, 64B and 2B back to back

Nothing printed between the calls; the registers kept in cells after each and printed at the end.
A D T X after each step:

| Step | Call | SINTRAN III | nd100x --shell |
|---|---|---|---|
| 1 | 22B 'ABCDEFGH' to 200B, D 041504B | 5 5 200 043510 | 240 240 200 043510 |
| 2 | 64B with that A, D 111111B | 5 5 1234 4321 | 240 240 1234 4321 |
| 3 | 2B 'X' to device 1, D not loaded | 130 130 1 4321 (skip) | the same |
| 4 | 2B 'B' to 377B, D not loaded | 123 123 377 4321 | the same |
| 5 | 2B 'B' to 377B, D 222222B | 123 123 377 4321 | the same |
| 6 | 2B 'X' to device 1, D 333333B | 130 130 1 4321 (skip) | the same |

After 2B and 22B, on the error return and on the skip return, D held what A held. ndmonlib does the
same. The only difference is the known one: device 200B answers 5 DEVICE NOT RESERVED on lane 2 and
240B in ndmonlib (BUGS M10, open).

The 041504B that MONTF printed is not seen when the calls are made back to back; not explained, and
not chased further, since MONUB measures the registers with nothing in between.
