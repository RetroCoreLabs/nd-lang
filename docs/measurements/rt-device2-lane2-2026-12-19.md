# Device 2 (the error device) of an RT program (lane 2, 2026-12-19)

Why: in sintranx, `RT UEXPS` of the User Environment (xmsg-200b-plan-2026-12-18.md section 21) stopped at its
first output, `OutByte (2B) of device 2 from an RT program: not measured` (P=141163, A=015, T=2). Device 1 of an RT
program was measured before (rt-loading-lane2-2026-12-05.md section 4, test-content-lane2-2026-12-17.md section
12); device 2 was not.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG` (nd100x repository
copy). Run by Claude for the owner with `tools/image/lane2-commands.sh` and
`tools/image/lane2-commands/DEV2E.cmds`, as SYSTEM on the console (terminal 1).

## The probe

`tools/image/nd100-probes/DEV2E.MAC`, loaded with RT-LOADER as DEV2E (segment 135B, ring 2, priority 50B), as DEV1L
was. It writes `E` (105B) and then `F` (106B) on device 2 with MON 2B, with no reservation, and prints on device 1
one line: for each call the return (S: skip, N: P+1) and A after it.

## What it printed

```
@RT DEV2E                       (no SET-ERROR-DEVICE typed since the start)
@EF
S 000105 S 000106
@GET-ERROR-DEVICE
ERROR DEVICE:      1
@SET-ERROR-DEVICE 1
@RT DEV2E
@EF
S 000105 S 000106
@SET-ERROR-DEVICE 37
@GET-ERROR-DEVICE
ERROR DEVICE:     37
@RT DEV2E
@
S 000105 S 000106
```

LIST-RT-DESCRIPTION DEV2E afterwards: PASSIVE, P 000042 (after its MON 0).

## Read

- With the error device 1 (the start value, which GET-ERROR-DEVICE shows as 1, and after SET-ERROR-DEVICE 1), an RT
  program's device-2 bytes come out on the console, skip return, A kept: the same as device 1.
- With the error device 37 (a terminal nobody was logged in on, as far as this run shows), the bytes did not come
  out on the console, and both calls still took the skip return with A kept. Where they went (terminal 37) could
  not be seen from this lane.
- Not measured: the error device a terminal with a user logged in; device 2 from a program on a terminal (not RT)
  with SET-ERROR-DEVICE set.

## Used by

ndmonlib `mon_2B_OutByte.c` (an RT program's device 2: the console when the error device is 1; another error device
stops by name) and the 2B YAML in both copies; test `test_sessions` (rt_programs, DEV2E).
