# Round 74: the named stops below MON 200B

Round 74 of the test system (sintranx m31, 253 programs, 10:35 to 12:10 on 2026-12-27). The results are in WSL
`~/ts62-work/res-r74-1.json` and `res-r74-2.json`. Each program's `kind` puts it in one group: 102 start, 86 print
nothing, 25 stop on a file, 22 end in a SINTRAN error, 17 give END OF FILE at load, and 1 reaches a part not built.

This list replaces the "Stops, ranked" table in `test-system-layout-2026-12-13.md`, which still names round-73 cases
that no longer stop.

## Named stops below 200B, most hit first

| # | Call | Case | Programs |
|---|---|---|---|
| 1 | 114B GetTimeUsed | "the host gives no instructions-a-second of this machine's CPU" | NC-A06:DOM |

That is the only stop in round 74 where ndmonlib names a call below 200B and says it is not built.

## Gone since round 73

- 70B TERMINAL-STATUS (INSTALL-FH-C01): it prints the list now. Every row of it is built from lane-2
  measurements (ndmonlib BUGS M155, corrected 2026-12-27).
- 321B function 7 (ADA-INST-DD-A00): it no longer stops. The program ends with "NO SUCH USER NAME IN MAIN
  DIRECTORY" for (ADA-COMMON), the same as on lane 2 (`test-system-layout-2026-12-13.md` lines 2886-2891).
- 70B RELEASE-DIRECTORY with no directory name (UE-INST-C07): not in round 74 as a stop. Whether UE-INST-C07 still
  reaches that line was not read here.

## What the other groups are

The 25 "stop on a file" and 22 "SINTRAN error" programs end with a SINTRAN message, not an ndmonlib stop. Most of
them end at @. They are left out of this list on purpose, because none of them names a MON call that is not built.
Four of them were left waiting in a MON call when the run ended: DMAC-1915E (1B), UE-MEMAIN-C03 (310B),
PICASSO-LINKER (1B) and STAR-TREK (1B). Whether that is the program's own wait for input or a stop was not read.
