# 2B and 22B to device numbers above 177B, from an ND-100 program (2026-12-11)

Probe `tools/image/nd100-probes/MONTF.MAC`, run with `tools/image/lane2-nd100.sh` (SINTRAN III VSX/500 L
on nd100x, the base pack ND5000.IMG, the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM, one boot). The
same PMONTF:PROG was then run in nd100x --shell (ndmonlib 7862d18). ndmonlib BUGS M10.

Each line: the test, N (back at P+1) or S (skip), then A D T X after the call, in octal. Tests 0-5 are
2B 'B', tests A-F 22B 'ABCDEFGH', to the device in T.

| Device | 2B SINTRAN III | 2B ndmonlib | 22B SINTRAN III | 22B ndmonlib |
|---|---|---|---|---|
| 200B | N, A 5 DEVICE NOT RESERVED | N, A 123B | N, A 5 DEVICE NOT RESERVED | N, A 240B |
| 377B | N, A 123B | N, A 123B | N, A 240B | N, A 240B |
| 400B | N, A 123B | N, A 123B | N, A 240B | N, A 240B |
| 1000B | N, A 5 DEVICE NOT RESERVED | N, A 123B | N, A 5 DEVICE NOT RESERVED | N, A 240B |
| 7777B | N, A 123B | N, A 123B | N, A 240B | N, A 240B |
| 77777B | N, A 123B | N, A 123B | N, A 240B | N, A 240B |

123B is NOT OPEN FOR SEQUENTIAL WRITE, 240B ILLEGAL DEVICE TYPE (the texts 64B printed). T and X came back
as loaded on both.

200B and 1000B are devices of the lane-2 generation; ndmonlib's device model does not have them, so they
stay different (BUGS M10). Not explained: D after the 2B calls. On lane 2 D held 041504B (the 'CD' loaded
before the preceding 22B) although a 64B with A 240B ran in between; ndmonlib gave D 240B there, which is
what 64B's measured rule says (MONPC: D holds the code). Measured cleanly afterwards with MONUA and
MONUB (`moncall-64b-2b-22b-d-register-2026-12-11.md`): 64B, 2B and 22B all leave D equal to A, on
lane 2 and in ndmonlib alike.

A sweep of every number 200B to 3777B (one 2B each, the number printed before the call) printed nothing on
lane 2 and was stopped by ESCAPE after 240 s; the probe was not kept.
