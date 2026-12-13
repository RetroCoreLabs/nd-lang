# 254B GetErrorDevice with nobody on terminal 1, lane 2 (2026-12-13)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-commands.sh` with
`ND_WORK_USER=SYSTEM`, `LANE2_TELNET_PORT=auto`, and the program PMONWD (probe
`tools/image/nd100-probes/MONWD.MAC`, built by `tools/image/lane2-nd100.sh` on the same day) put on SYSTEM.
Run by an AI session; no real ND hardware.

Why: the sintranx B2 sweep (sintranx BUGS S85) stopped seven programs (DS-SERVICE-C02, BACKUP-SERV-H01,
BACKUP-SERV-H04 and four XMSG-XR* :BPUN) at 254B with no user on terminal 1; batch 3
(`nd100-calling-forms-batch3-2026-12-09.md`) had measured 254B only with SYSTEM on terminal 1.

## Steps

1. SYSTEM on terminal 1 typed SET-AVAILABLE.
2. On the telnet terminal: ESCAPE, SYSTEM logged in (terminal 39). WHO-IS-ON: 1 SYSTEM, 39 SYSTEM, 670 SYSTEM.
3. Terminal 1: LOGOUT (--EXIT--).
4. Terminal 39: WHO-IS-ON: 39 SYSTEM, 670 SYSTEM only. Then PMONWD.

## Rows (terminal 39, terminal 1 logged out)

A D T X loaded 11 22 33 44 (octal) unless the probe says otherwise; N = back at P+1.

```
a N 000001 000000 000033 000044
b N 023365 000022 000033 000044
c N 001004 136062 000000 000044
d N 051117 032704 000001 000044
e N 113511 046160 000004 000044
f N 002124 151531 000000 000044
g N 012110 010305 000006 000044
h S 000002 000022 000000 000327
i S 000007 000022 000000 000334
j S 000010 000022 000000 000340
k S 000000 000022 000000 000344
l S 000006 000022 000000 000351
```

## What the rows say

- Row a, **254B**: A 1 (the error device), **D 0** (no RT description), T X as loaded, P+1. With SYSTEM on
  terminal 1 the same row gave D 023337B, BAK01 (batch 3, and again on terminal 1 in the build run of this day).
- Rows b to l are the same as batch 3's terminal-39 rows: 30B gives BAK02, 152B and 250B do not depend on
  terminal 1.
- Built in ndmonlib `mon_254B_GetErrorDevice.c` (BUGS M104).
