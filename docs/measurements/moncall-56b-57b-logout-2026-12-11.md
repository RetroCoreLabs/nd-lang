# MON 56B and 57B across a log-out, from an ND-100 program, on lane 2 (2026-12-11)

Measured by an AI session on lane 2, a private copy of the pack: MONUP and MONUQ assembled and linked as
SYSTEM (`lane2-nd100.sh`), then `lane2-commands.sh` as LANE2 on terminal 1 with both programs put on LANE2:
PMONUP, PMONUQ, `LOGOUT`, ESCAPE, a new log-in as LANE2, PMONUQ.

```
PMONUP
a N 000000 000000 000000 000000 000000 000000
b N 000000 000000 000000 000000 000000 000000
c N 000000 000001 000002 000003 000004 000005
PMONUQ
a N 000000 000001 000002 000003 000004 000005
LOGOUT ... ENTER LANE2 ... OK
PMONUQ
a N 000000 000000 000000 000000 000000 000000
```

So the five words do not last past a log-out. Whether the log-out or the new log-in clears them is not told
apart (the same user logged in again on the same terminal). Built in ndmonlib da61d0c (NDInsight 70086479;
nd500x 993a04c, nd100x 2f22d9f): `mon_session_logout` sets them to zero (ndmonlib BUGS.md M95).

The probes: `tools/image/nd100-probes/MONUP.MAC` (57B, 56B with 1 2 3 4 5, 57B) and `MONUQ.MAC` (57B alone).
No real ND hardware.
