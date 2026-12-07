# 313B InBufferState from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 313B with T 1 in its main loop after the connection is made (P 130707B in a
headless sintranx run). ndmonlib had the ND-500 form only (probes MC23, MC26).

## The probe

`tools/image/nd100-probes/IBSTA.MAC`, a background program, nothing typed ahead. For T = 1 and 0 it loads A
with 12345B and does MON 313. Each line is T, N (back at P+1) or S (back at P+2), A and X after the call, in
octal.

## Result (the console log of the run)

```
@PIBSTA

000001 S 000000 000000
000000 N 000240 000000
```

- T 1: the skip return with A 0 (bytes in the buffer) and X 0 (bytes until a break character).
- T 0: back at P+1 with 240B. From an ND-500 program 0 is taken as the own terminal; from an ND-100 program it
  is not.

## Not measured

Bytes typed ahead from an ND-100 program, any other T, an RT program.
