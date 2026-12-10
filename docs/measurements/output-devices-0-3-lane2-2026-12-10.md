# Output calls on logical devices 0 and 3, lane 2, 2026-12-10

Measured for BUGS.md H19 (the output calls other than 2B to a logical device that is not the terminal).

**Machine:** SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (lane 2), a private copy of the
lane-2 pack made by `tools/image/lane2-probes.sh` (no telnet, no shared ports). Work user LANE2, background
program at the console. Compiled by PLANC-500 G00, linked by ND Linker B01 on lane 2 (`LANE2_LINK_ALL=1`).

**Probes:** `tools/image/nd500-probes/DEV504.PLNC` (device 3) and `DEV505.PLNC` (device 0). Each calls 2B,
22B, 24B, 162B and 504B on the device (8 bytes `PQPQPQPQ`; 162B and 504B with count 8), then 122B ReserveResource
of the output part with WaitFlag 1, then the five calls again, then 123B. Each line: the call, N (normal return) or
R (error return, `ON ROUTINEERROR`), ERRCODE (octal), and the third output (162B's ReturnStatus, or 122B's status;
123456B was put there before the call). Octal.

## Device 3 (paper tape punch 1; on this pack the one character device below 100B that is no terminal)

| call | not reserved | after 122B (status 0, reserved by the program) |
|---|---|---|
| 2B | R 5 | N |
| 22B | R 5 | R 240 |
| 24B | R 5 | R 240 |
| 162B | R 5 | N, ReturnStatus 0 |
| 504B | R 5 | N |

123B: normal return. Nothing reached the console in either half (the probe's own lines only).

## Device 0

| call | before 122B | after 122B (status 37777777777B = -1) |
|---|---|---|
| 2B | N | N |
| 22B | N | N |
| 24B | N | N |
| 162B | N, ReturnStatus 0 | N, ReturnStatus 0 |
| 504B | N | N |

123B: normal return. Nothing was printed by any of the calls.

## What ndmonlib does with it

ndmonlib e9571ec (device 3) and ccb4122 (device 0): the same answers from an ND-500 program. Where SINTRAN III takes
the bytes for device 3 (2B, 162B, 504B after 122B) the emulator has no punch, so the program stops by name. Not
measured, and stopped by name: these calls from an ND-100 program on device 3 (and 22B, 24B on device 0); device 3
reserved by another program; DVIO 511B on device 3.
