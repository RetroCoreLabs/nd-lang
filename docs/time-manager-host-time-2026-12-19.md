# The SINTRAN III time manager, and whether sintranx can use host time (2026-12-19)

Asked by Ronny: "a deep dive into 'time manager' to see if we could use host time instead of ticking
the time with the clock driver on l13".

**Status: round 1 - the first map.** Sections 1 and 2 are read in the carved L07 bytes and in the
code. Section 3 (the answer and the design options) is a first answer; round 2 adds the full carve
of every time call, the lane 2 measurements, and the carved listings in NDInsight.

Tags: **[V]** read by this lane in the carved L07 bytes (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/`, disassembled with `nd100-dis`), **[S]** read in
the NPL source (NDInsight `SINTRAN/NPL-SOURCE/NPL/`, a different revision: logic and names only),
**[C]** read in our code, **[P]** a peer's finding not yet re-checked by this lane, **NOT VALIDATED**
for anything else. Symbol values are from L07 `SYMBOL-1-LIST` / `SYMBOL-2-LIST`.

## 1. How SINTRAN III keeps time

### 1.1 The cells

| Name | Address | What it is | Tag |
|---|---|---|---|
| `ATIME` (`ATIM1`/`ATIM2`) | `004136B`-`004137B` | 32-bit count of clock interrupts since start. Counted on level 13. | [V] (ENT13 below) |
| `MTIME` (`MTIM1`/`MTIM2`) | `004140B`-`004141B` | 32-bit "monitor time": the same count, but stepped on the monitor level, one tick at a time, until it equals `ATIME`. | [V] (ICLK pool word 033072B = 004140B) [S] (KALDR) |
| `9CLO0`..`9CLO6` | `004127B`-`004135B` | the calendar: basic units in the second, seconds, minutes, hours, day, month, year. | [S] KALDR; addresses [V] in the symbol list |
| `BTIMQ` | `004012B` | head of the time queue: RT descriptions in time order, linked through word 0 (`TLINK`), due time in words 4-5 (`DTIME`). | [V] (ICLK) |
| `MQUEU` | `004011B` | the monitor queue: datafields waiting for the monitor level (level 2). | [P] RTSLI README 5a |
| per program `CPUTI` | slicer record, bank `GLTMB`, `GTSLT` + 5 x (RT description number), words 2-3 | the program's CPU time in clock ticks. | [V] (ENT13, TUSED) |

### 1.2 Level 13: ENT13 (`026-S3IMPIT`, `071153B`) [V], [S] `MP-P2-2.NPL` 070773-071037

```
ENT13:  IOX 13 with 062001B           ; clear/re-arm the real-time clock ("FREQU+60001")
        ATIME := ATIME + 1            ; 32-bit, LDD/RADD/STD on 004136B
        A := PVL and 170B             ; which level was interrupted
        if it was level 1 (ALEVB) or level 4 (BLEVB):
            CPUTI[number of CURPROG] := CPUTI + 1     ; the running program's CPU time
            if RTACCFLAG <> 0: call NACCOUNT          ; accounting
        call RTACT                    ; put the clock datafield on the monitor queue, ask for level 2
        call SHISTI                   ; histogram sampling
        wait for the next interrupt   ; JMP back to the level's wait (071151B)
```

That is all level 13 does for time. Everything else is done on the monitor level.

### 1.3 Monitor level: ICLK (`026-S3IMPIT`, `033073B`) [V]

```
ICLK:   call KALDR                     ; catch MTIME up with ATIME, step the calendar
        IOF; call 500HI; call CLXMS; ION   ; ND-500 and XMSG clock work (not read yet)
loop:   X := BTIMQ                     ; first program in the time queue
        if X = -1: return              ; empty
        if MTIME - DTIME(X) < 0: return; not due; the queue is in time order
        if status bit 12 of X is clear:  BTIMQ := TLINK(X); TLINK(X) := 0
        call RTENT                     ; start / restart the program (puts it in the execution queue)
        goto loop
```

### 1.4 KALDR, the calendar [S] `XC-P2-2.NPL` 027247-027320 (L07 bytes not found yet, see open items)

```
KALDR:  while ATIM2 - MTIM2 > 0:       ; one pass per tick that the monitor level has not seen
            MTIME := MTIME + 1
            9CLO0 := 9CLO0 + 1         ; basic units; carry into seconds, minutes, hours,
            ... carry by the STRT table; days by MONTH/MNTH1 (days of the month, leap year = year and 3 = 0)
```

So **no tick is lost when the monitor level is late**: level 13 only counts, and the monitor level
replays every missed tick through the calendar and the time queue, in order.

### 1.5 The monitor calls (workers from `MCTAB` at `005620B` in `044-S3IDPIT`) [V]

`MCTAB` was checked against names: every slot below lands on the symbol of the call's name.
Page table 10 = RPIT, image `025-S3IRPIT` (load `032000B`).

| Call | Worker | What the worker does | Tag |
|---|---|---|---|
| 11B TIME | `TIME 040747B` | A,D := `ATIME`: the raw tick count since start. | [V] |
| 113B CLOCK | `CLOCK 040756B` | reads the seven calendar words (not read in full yet). | [V] address, body round 2 |
| 114B TUSED | `TUSED 041303B` | A,D := `CPUTI` of `CURPROG`: **CPU ticks of the calling program**, not elapsed time. | [V] |
| 104B HOLD | `HOLD 040645B` | count and unit through `CLCON 041235B` to ticks; `DTIME := ATIME + ticks`; `TTIMQ 011100B` puts the program in the time queue; status bits set; leaves the execution queue. | [V] outline |
| 267B TMOUT | `TMOUT 040713B` | the same shape as HOLD (`CLCON`, `ATIME`, `TTIMQ`), other status bits. | [V] outline |
| 101B SET, 102B ABSET, 103B INTV | `SET 040470B`, `ABSET 040527B`, `INTV 040444B` | put an RT program in the time queue (relative, absolute clock time, interval). | [V] addresses only |
| 111B UPDAT | `UPDAT 041147B` | sets the calendar (already carved for ndmonlib `mon_clock_set`). | [P] ndmonlib `mon_clock.h:45-56` |
| 112B CLADJ | `CLADJ 041037B` | adjusts the clock; calls `KALNX` [S]. | [V] address |
| 135B RTWT, 136B RTON | `RTWT 032650B` (page table 0), `RTON 072045B` | wait / wake, no time. | [V] addresses |

### 1.6 The slicer

RTSLI is an RT program started every 25 basic units (500 ms) from the time queue (INTV 25, unit 1).
It reads each time-sliced program's `CPUTI` to decide when its slice is used up, and the low 4 bits
of `CPUTI` as a "random" extra. Full carve: NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/RTSLI/README.md` [P, partly re-checked here: the
ENT13 bytes match].

## 2. How ndmonlib and sintranx keep time today [C]

sintranx runs no SINTRAN code and has **no level 13 and no clock driver**: the program CPUs get no
clock pulse and run on level 0 with interrupts off (sintranx `src/subsys/nd100/nd100.c:18-20`).
Time answers are made by ndmonlib from the host clock (ndmonlib `058c7e6`, `src/support/mon_clock.c`).

There is one tick: the kernel thread calls `mon_slicer_tick` every 20 ms of host time
(`src/run/run.c:477-483`, installed at `:519` with `sx_kernel_set_clock(..., 20u)`). Its loop
(`src/kernel/kernel.c` `run_clock`) makes up every missed tick at once, which is what KALDR does for
`MTIME`. The tick drives only the slicer's records (RTSLI every 25th tick), which LIST-RT-PROGRAMS
prints; nothing in sintranx lets a priority decide who runs (agent read of the code, not one by one
checked by this lane: NOT VALIDATED).

| SINTRAN | ndmonlib today | Same? |
|---|---|---|
| 11B = `ATIME`, ticks since start | monotonic host time since `mon_clock_system_start`, / 20 ms (`mon_clock.c:254-270`) | same unit; same value if the tick is 20 ms |
| 113B = the calendar words | `time(NULL)` + `clock_offset`, 30 years back (`mon_clock_now_units`, `mon_date_host_to_sintran`) | yes, by Ronny's date rule |
| 114B = **CPU ticks** of the calling program (`CPUTI`, sampled on each tick) | instructions the CPU ran / the machine's instruction rate (`src/handlers/mon_114B_GetTimeUsed.c:37-57`, `mon_cpu_time_units`) | close in meaning (CPU time, not waiting time); not the same counting: SINTRAN samples whole ticks, ndmonlib counts instructions. Note: SINTRAN's `CPUTI` is per RT description and RTENT sets it to 0 at each start (RTSLI README section 3) - whether 114B on lane 2 follows the log-in or the program start is for round 2 |
| 104B / 267B: wait in the time queue | `mon_clock_hold_call*`: the program's thread waits on the host monotonic clock (`mon_clock.c:320-360`) | outcome alike; no shared queue, no tick rounding |
| 111B set the clock | `mon_clock_set`: offset on the host clock | yes |
| deterministic runs | `mon_clock_set_deterministic`: fixed instant, 11B and 114B give 0 | a test aid, not SINTRAN |

nd100x itself (real SINTRAN booted, lane 2) already drives level 13 from host time: its clock device
fires every 20 ms of host monotonic time by default (`src/devices/rtc/device_rtc.c:56-64`), not by
instruction count.

## 3. First answer (round 2 completes it)

sintranx **already uses host time** for every time call. What the tick still decides in SINTRAN, and
what host time would have to copy:

- **CPU time (114B, the slicer, accounting):** counted by sampling which program runs when the tick
  comes. Host time can measure it better (per thread CPU clock), but the numbers then differ from
  SINTRAN's sampled ones. ndmonlib today counts instructions over the CPU rate.
- **Order of RT wake-ups:** SINTRAN wakes in `DTIME` order, all due programs in one monitor-level pass,
  and two programs due on the same tick start in queue order. Separate host timers per thread keep
  none of that.
- **Resolution:** 11B moves in steps of one tick; between two ticks a program reads the same value.
  Host time divided by 20 ms keeps that.
- **A host clock jump:** 11B and the waits use the monotonic clock (no jump); 113B uses `time(NULL)`
  and jumps with the host.
- **Time-slicing and priorities:** sintranx has no scheduler (each terminal has its own host thread),
  so there is nothing to slice yet.

To do in round 2: the full carve of CLOCK, HOLD, TMOUT, SET/ABSET/INTV, CLADJ, KALDR in L07 bytes;
lane 2 measurements (tick length, 11B and 113B resolution, 114B against a busy and an idle program);
the carved listings in NDInsight beside the S3FS carve; design options and a recommendation.
