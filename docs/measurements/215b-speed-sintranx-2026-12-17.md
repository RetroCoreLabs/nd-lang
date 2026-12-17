# 215B: why UE-RENAME-A01 made only ~100 calls in round 16 (MON lane 2, 2026-12-17)

Follows `215b-lane2-2026-12-17.md`. Measured only; no code was changed.

## How

One headless sintranx at a time (SDL dummy video, own MCP port), on a fresh copy of round 16's root
(`~/ts16-work/root-src`, SYSTEM holds 410 files), logged in as SYSTEM. `UE-RENAME-A01` typed, the clock run
until the terminal is back at `@`. At that moment the CPU time of every thread of the process was read from
`/proc/PID/task/*/stat` (user and system seconds). The same root copy in nd100x shell mode for comparison.
perf could not be used: `perf_event_paranoid` is 2 on this WSL and that is a system setting.

## Results

| Build | Run time | 215B calls | Calls per second | CPU of the `kernel` thread (runs every ndmonlib call) | CPU of the main thread |
|---|---|---|---|---|---|
| sintranx round 16 (`~/sintranx-test/build-20261214-r16`, sintranx 5f24513, ndmonlib 45a855d), MON log on | 10.3 s | 4048 | about 390 | - | - |
| the same, MON log off | 9.9 s / 11.0 s (two runs) | - | about 400 | 9.83 s user, 0.72 s system | 1.42 s |
| sintranx today (`~/repos/sintranx/build`, e99bbb7, ndmonlib ff3b3d3), MON log on | 1.84 s | 4048 | about 2200 | - | - |
| the same, MON log off | 1.85 s / 1.79 s | - | about 2250 | 0.86 s user, 0.27 s system | 1.13 s |
| nd100x shell mode (its pinned ndmonlib) | 1.4 s | 4048 | about 2900 | - | - |

Each run ended by itself at `@` after an empty line, as on lane 2.

## Reading

- In the round-16 build the time was CPU work INSIDE the monitor calls, on the SINTRAN kernel thread (9.8 of
  about 10 s). It was not time lost handing the call over to that thread: the handover suspect is not it
  for this program. About 2.4 ms of kernel-thread CPU per 215B call.
- ndmonlib 3fcfb07 ("215B and 273B: the file of an object index is found with one reading of USERS.JSON, not
  one per file in the folder") came after round 16. It is the only change to this code path between the two
  ndmonlib versions (git log of the file layer). With it the kernel thread needs 0.86 s for the whole run. That
  the speed-up comes from this commit is read from the log and the thread times, not from a run of each
  commit - NOT VALIDATED commit by commit.
- What is still not explained: in round 16 itself only 95 calls were made before the runner's ESCAPE. The
  runner waits for 2.5 s of quiet after typing the name, types HELP, waits again, then ESCAPE - about 5 s or
  more. At 400 calls a second the round-16 build alone makes 2000 calls in 5 s. So the round-16 run was about
  20 times slower again. Two things were different there and were not measured: UE-RENAME-A01 was the 12th row
  in the same sintranx (terminal 7, 11 programs before it), and a second sintranx ran at the same time.
  NOT VALIDATED.

## Commands

The script (`m2-speed.py`, not kept) started `sintranx --root COPY --user SYSTEM --mcp-port PORT [--mon-log]`
and drove it with `~/repos/sintranx/src/tools/sintranx_mcp.py` (open_terminal, send, output, at_prompt), as the
round-14 runner `~/ts14-evidence/scripts/runner.py` does.
