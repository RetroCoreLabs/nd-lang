# The SINTRAN III time manager, and whether sintranx can use host time (2026-12-19)

Asked by Ronny: "a deep dive into 'time manager' to see if we could use host time instead of ticking
the time with the clock driver on l13".

**Status: round 2.** Section 1 is read in the carved L07 bytes; the listings and pseudo-code are in
NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/time-manager/` (README and `listings/`).
Section 2 is read in our code. Section 3 is the answer, section 4 the lane 2 measurement.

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

### 1.4 KALDR, the calendar [V] `061-S3IECOM` (load 026000B) 027345B; [S] `XC-P2-2.NPL` 027247-027320

The L07 bytes are in the ECOM segment, not in the resident image (which reads 0 there). Its first
loop is `LDA ATIM2 ; SUB MTIM2 ; if <= 0 return ; MTIME += 1 ; MIN 9CLO0 ...`, as the NPL below.
MONTH/MNTH1 are beside it (027307B/027310B), so ndmonlib's note that "L07's own MNTH1 reads 0 in the
carve" (`mon_clock.c`, before `mnth1`) looked in the wrong image; the L07 code does the same as K05's.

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
| 113B CLOCK | `CLOCK 040756B` | copies the seven calendar words `9CLO0`..`9CLO6` to the caller's array. | [V] |
| 114B TUSED | `TUSED 041303B` | A,D := `CPUTI` of `CURPROG`: **CPU ticks of the calling program**, not elapsed time. | [V] |
| 104B HOLD | `HOLD 040645B` | count and unit through `CLCON 041235B` to ticks; `DTIME := ATIME + ticks`; `TTIMQ 011100B` puts the program in the time queue; status bits set; leaves the execution queue. | [V] outline |
| 267B TMOUT | `TMOUT 040713B` | the same shape as HOLD (`CLCON`, `ATIME`, `TTIMQ`), other status bits. | [V] outline |
| 101B SET | `SET 040470B` | `DTIME := ATIME + CLCON(count, unit)`; status bit 11 := 0 (relative); `TTIMQ`. | [V] |
| 102B ABSET | `ABSET 040527B` | checks the clock time given; `DTIME` from the calendar and `MTIME`, a day on if passed; status bit 11 := 1 (a clock time); `TTIMQ`. | [V] outline |
| 103B INTV | `INTV 040444B` | words 6-7 := the interval; status bit 12 := 1 (periodic). | [V] |
| 111B UPDAT | `UPDAT 041147B` | sets the calendar (already carved for ndmonlib `mon_clock_set`). | [P] ndmonlib `mon_clock.h:45-56` |
| 112B CLADJ | `CLADJ 041037B` | ticks := `CLCON`; the calendar is stepped (`KALNX`, ECOM 027335B); then **every program in the time queue with bit 11 set (waiting for a clock time) has its `DTIME` moved by the same amount** and is put back; relative waits are not moved. | [V] outline |
| (queue) | `TTIMQ 011100B`, `FTIMQ 011144B` (resident) | put in / take out of the time queue; the queue is in `DTIME` order. Tie order: NOT VALIDATED. | [V] |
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

## 3. Can sintranx use host time instead of a level-13 tick?

**Yes - and it already does.** sintranx has no level 13; every time call is answered from the host
clock. The real question is what SINTRAN's tick *decides* that host time must still copy. From the
carve (section 1), each behaviour and what host time does to it:

| Behaviour that depends on the tick | In SINTRAN (section 1) | With host time |
|---|---|---|
| What a program reads between two ticks | 11B gives `ATIME`: the same value until the next tick; 113B gives the calendar words, also stepped per tick (unit 9CLO0 = 1/50 s) | ndmonlib divides host time by 20 ms: the same steps. The phase differs (SINTRAN's ticks start at its own start), which no program can see |
| Order of RT wake-ups | one time queue in `DTIME` order; on each tick every due program is started in queue order, before the monitor level does anything else | **missing today** (no time queue, section 2). Separate host timers per program thread would lose the order; one queue on the kernel thread keeps it |
| Late monitor level | level 13 only counts; KALDR replays each missed tick, so no wake-up and no calendar step is lost | the kernel thread's `run_clock` already makes up each missed 20 ms step the same way (`src/kernel/kernel.c`) |
| Due time of a wait | `DTIME = ATIME + ticks` (SET, HOLD, TMOUT), compared with `MTIME` | host monotonic time + the wait; rounding to whole ticks is the only difference (SINTRAN: a wait of n ticks ends between n-1 and n tick lengths later, NOT VALIDATED by measurement) |
| CPU time (114B, the slicer, accounting) | sampled: each tick adds 1 to the running program, only if level 1 or 4 was interrupted | ndmonlib counts instructions over the CPU's rate (section 2). Closer to true CPU time; differs from SINTRAN for short programs (SINTRAN can show 0) and is not the low-bit "random" source RTSLI uses |
| Time-slicing and priorities | RTSLI every 25 ticks, by `CPUTI` | sintranx runs it on its 20 ms tick, as records only; nothing chooses who runs |
| Setting the clock | UPDAT sets the calendar; CLADJ moves the calendar **and moves every ABSET wait (bit 11) with it**; relative waits stay | `mon_clock_set` keeps an offset; no queue to move |
| The host clock jumps (daylight saving, a time sync) | cannot happen: SINTRAN's calendar only moves by ticks, UPDAT and CLADJ | 11B and waits use the monotonic clock: no jump. 113B and file dates use `time(NULL)`: they jump, like an UPDAT nobody gave. With a time queue, ABSET waits would have to be moved as CLADJ moves them |

### The design options

**A. Today's way, kept: host time per call, no queue.** Keeps 11B/113B values and their steps; 104B and
267B work. Changes: no RT program can be started by time (101B-103B, 126B-130B stay stubs), no wake-up
order, LIST-TIME-QUEUE impossible.

**B. One time queue in ndmonlib, stepped by the kernel thread's 20 ms tick (SINTRAN's own shape).**
`ATIME` is computed from the host monotonic clock (whole 20 ms steps since the system start, as 11B is
now); each tick of `run_clock` does what ICLK does: step `MTIME` up to `ATIME` one tick at a time and
start every due program in `DTIME` order; INTV programs are queued again; 104B/267B become queue
entries instead of a sleep on the program's thread. Keeps: the order, the same-tick grouping, the
catch-up, CLADJ's two kinds of waits, LIST-TIME-QUEUE. Changes: a wake-up comes on the next tick, as in
SINTRAN, not to the microsecond. Cost: the queue (small) plus making "start a program" go through it
(the same work as the guide page's proposal 1).

**C. One time queue with an exact host timer for its first entry (no tick).** Like B, but the kernel
thread sleeps until the first `DTIME` instead of waking every 20 ms. Keeps the order; loses the
same-tick grouping unless `DTIME` is kept in whole ticks. Saves the idle wake-ups; the 20 ms tick is
already there for the slicer, so it saves nothing today.

**D. A real level-13 clock driving each program CPU.** Not proposed: the program CPUs run no SINTRAN
code to take the interrupt, and every time answer is already right from host time.

### Recommendation

**B.** Use host time for the time itself (as now), and add SINTRAN's one time queue stepped on the tick
the kernel thread already has. It is the only option that keeps the wake-up order and CLADJ's rule while
needing no new clock. With it:

- keep 11B and 113B as they are (host time, 20 ms steps, Ronny's date rule);
- on a host calendar jump (113B moved by more than a few ticks against the monotonic clock), move ABSET
  waits as CLADJ does, and leave relative waits; NOT VALIDATED: what SINTRAN's UPDAT does to ABSET waits
  (UPDAT's tail not read);
- CPU time: keep the instruction count, and write down that it is not SINTRAN's sampled count; if a
  program is found that needs the sampled one, count a tick to the program running on each 20 ms step;
- deterministic runs: the queue steps on a counted tick instead of the host clock (as nd100x's
  `--rtc=ticks`).

It is the same step as item 1 of `docs/sintran-guide-vs-sintranx-2026-12-19.md` section 3; one design
covers both.

## 4. Measured on lane 2

Run 2026-12-19 with `tools/image/lane2-commands.sh` and `tools/image/lane2-commands/TM1.cmds`
(private copy of the lane-2 pack, SINTRAN III VSX/500 L on nd100x, user LANE2 on terminal 1, idle
machine). Two host waits of 120 s between readings:

| Reading | DATCL | TIME-USED: CPU | TIME-USED: logged on |
|---|---|---|---|
| 1 | 09.34.39 | 0 s | 21 s |
| 2 (after 120 s + typing) | 09.36.42 | 0 s | 2 min 25 s |
| 3 (after 120 s + typing) | 09.38.46 | 0 s | 4 min 29 s |

- SINTRAN's calendar moved 123 s and 124 s, the logged-on time 124 s and 124 s, over host waits of 120 s
  plus the typing and prompt waits between the readings (a few seconds; the run does not stamp host
  time per line, so the exact host interval is NOT VALIDATED to the second). The clock keeps host wall
  time: nd100x's clock device fires every 20 ms of host time (section 2).
- An idle terminal's CPU time stays 0: CPU time is not elapsed time.
- `LIST-RT-DESCRIPTION DUMMY` after about 5 minutes: ACTIVE, priority 0, START ADDRESS 40441B, P 040442B,
  **"ND-100 CPU TIME USED: 0 BASIC TIME UNITS"**. DUMMY's code is `WAIT` (section 1, NDInsight README),
  and ENT13 counts CPU time only when level 1 or 4 was interrupted; DUMMY idles in `WAIT`, so it is never
  counted. This agrees with the carve; why `WAIT` leaves no level 1 time to count is read from the
  instruction, not traced (NOT VALIDATED by a trace).
- `LIST-RT-PROGRAMS` answered PROTECTED COMMAND for user LANE2 (needs SYSTEM).

Not measured this round: 11B's step (it needs a probe program reading 11B in a loop) and the 104B
rounding to whole ticks. The earlier probe MC29 gave 50 units a second for 11B (ndmonlib `mon_clock.c`
comment before `mon_clock_system_basic_units`) [P].

### 4b. The time queue through its commands (run TQ2, 2026-12-19)

How it was run:
- `tools/image/lane2-commands.sh` with `tools/image/lane2-commands/TQ2.cmds`, on a private copy of the
  lane-2 pack, as SYSTEM on terminal 1.
- Two RT programs were loaded with RT-LOADER, from `tools/image/nd100-probes/TQA.MAC` and `TQB.MAC`:
  TQA (segment 135B, priority 50B) writes `A` and ends; TQB (segment 136B, priority 60B) writes `B`.
- The commands SET, INTV, CLADJ and PRIOR are table entries that run MON 101B, 103B, 112B and 110B
  with a parameter list (ndmonlib `mon_s3cp_cmdtable_gen.c` rows 18, 20, 25, 23). So this measures
  the workers, but not the ND-100 calling form of a program's own MON (its error returns, address 0
  for "itself").

| Step | Typed | Seen |
|---|---|---|
| 1 | `RT TQA`, `RT TQB` | `A`, `B`, each right after its command |
| 2 | `SET TQA,5,2`, `SET TQB,5,2`, `LIST-TIME-QUEUE` | both in the list among the system programs (RTSLI, TIMRT, MTSERV, BOPCOM, PROMAN, NKNAME, BPTMP, NKSERV, XMFIDO); 8 s later `A` then `B`, and neither is in the list any more |
| 3 | `INTV TQA,3,2`, `SET TQA,2,2`, then 11 s, `ABORT TQA` | one `A` before the wait and four during it: the first start after the SET, then one every 3 s. After ABORT, TQA is out of the list and writes no more |
| 4 | `SET TQB,30,2`, then `CLADJ 60,2` | DATCL 09.36.50 before, 09.37.54 after: the calendar moved 60 s plus the typing. TQB stayed in the list; its `B` came only in the 30 s wait after it, so **CLADJ did not move the relative (SET) wait**, as the carve says (section 1.5) |
| 5 | `PRIOR TQA,70`, `LIST-RT-DESCRIPTION TQA` | PRIORITY `106B` in both the INITIAL and the ACTUAL line: the command reads 70 as decimal (70 = 106B), and PRIOR sets the initial priority as well as the actual one |

What it does not settle:
- **The tie order** of equal due times: the two SETs in step 2 were typed a few seconds apart, so
  TQA's due time was earlier. `A` before `B` shows only that.
- **The order the list prints in** changed between looks for the periodic system programs. That
  agrees with a list kept in due-time order, but it is NOT VALIDATED (no due times are printed).
- An ABSET wait under CLADJ (should move, by the carve) was not run: ABSET needs a clock time the
  command file cannot work out.
- 106B CONCT (start on a device interrupt) was not run.

### 4d. MON 101B from a background program (run TQ3, 2026-12-19)

How it was run:
- `tools/image/lane2-commands/TQ3.cmds` loads TQA and TQB as in TQ2, then runs
  `tools/image/nd100-probes/TQC.MAC` from the terminal as SYSTEM, which makes it a background program.
- TQC calls 151B for TQA and TQB, then `MON 101` (SET TQA, 3 s) with A the address of the list
  (RT description, count, unit).

What it showed:
- SINTRAN stopped the program at once: `ERROR 00 AT 12; ILLEGAL MONITOR CALL 101`, then the
  error-device message `15B:0B ... BAK01.12B ... Illegal monitor call, Monitor call number...101B`.
  **A background program may not call SET.** Neither program was started, and LIST-TIME-QUEUE
  showed only the system programs.
- The 151B results that TQC printed came out as garbage (`!Bz[d M"z^z`): the probe's octal print
  routine is wrong, so the probe needs fixing.
- The same-tick order and an ABSET wait under CLADJ were therefore not measured. Measuring them
  needs TQC loaded and started as an RT program.
- 102B, 103B and 110B were not reached. Whether they are refused to background programs too is
  NOT VALIDATED.

What was built from TQ2 and TQ3 (ndmonlib `c5f83a7`):
- the queue (`src/support/mon_timeq.c`), stepped first in each 20 ms tick;
- the @ prompt commands SET, INTV, CLADJ and PRIOR, and ABORT of a queued program;
- open cases in ndmonlib `docs/BUGS.md` M171. The MON calls themselves are still stubs.

### 4e. The time calls from an RT program (runs TQ4 and TQ5, 2026-12-19 and 20)

How it was run:
- `tools/image/lane2-commands/TQ4.cmds` loads TQA, TQB and `tools/image/nd100-probes/TQC.MAC` as RT
  programs (TQC on segment 137B, priority 40B) and gives `RT TQC`.

What happened:
- TQC wrote its first marker `1`, after its two 151B calls.
- Then SINTRAN stopped it: `ERROR 15B:15B ... TQC.661B, Page fault for non-demand, Page number 102B`.
  LIST-RT-DESCRIPTION TQC afterwards showed P 000661, X 142440, T 3, A 034216, D 50, L 040471.
- 661B lies past the end of TQC's code and data. So the program went wild after the first marker:
  in or after the first MON 101B, or in the marker routine's return. Which one is NOT VALIDATED.
- TQB was never started.
- CLADJ 60,2 moved DATCL from 09.37.56 to 09.39.01, as in TQ2.

Nothing about the time calls was learnt from this run.

**The cause (run TQ5, 2026-12-20): a fault in the probe, not in SINTRAN.** `tools/image/nd100-probes/TQD.MAC`
writes a letter after every monitor call. The assembler's own messages, in the transcript of both runs, say
`ILL. MNEMONIC SA` and `ILL. MNEMONIC SB`: SA and SB are instruction names in MAC, so they cannot be labels,
and the two SET parameter lists were assembled wrong. With them, SET stopped TQD with `15B:1B Illegal
RT-program address` at once. The 151B answers were right (all three of TQA, TQB and DUMMY gave an address, not -1).
The labels are now QSA and QSB in TQC and TQD.

**Run TQ4 again with the fixed TQC (2026-12-20), lane 2.** TQA (priority 50B) writes A, TQB (60B) writes B.
TQC (40B) wrote, in this order: `1 B A X B A Y A A A A W P Z`, then after `CLADJ 60,2` a `B`.

| Step | Calls (MON form, register A = address of the parameter list) | Seen | What it shows |
|---|---|---|---|
| 2 | 101B SET TQA 3 s, then 101B SET TQB 3 s, in one tick; 104B HOLD 5 s | B, A, then X | both started; B ran first |
| 3 | SET TQB 3 s, then SET TQA 3 s; HOLD 5 s | B, A, then Y | B ran first again, whichever was SET first: on one CPU the higher priority runs first. Whether SINTRAN started them in queue order cannot be seen from this (NOT VALIDATED) |
| 4 | 103B INTV TQA 2 s, SET TQA 1 s, HOLD 7 s, 105B ABORT TQA | A four times, then W | one start after the SET, then one every 2 s (1, 3, 5, 7 s); ABORT stopped the interval starts (no A after W) |
| 5 | 110B PRIOR TQB with the word 70B | P; LIST-RT-DESCRIPTION TQB shows 70B for INITIAL and ACTUAL | 110B takes the number as it is. The command PRIOR reads it as decimal (TQ2) |
| 6 | 113B the clock, 102B ABSET TQB at the same time one minute on | Z; TQB is listed in LIST-TIME-QUEUE, its description shows ABSET | ABSET puts the program in the time queue with the clock-time mark |
| - | the command CLADJ 60,2 | B at once; TQB leaves the queue | CLADJ moves a clock-time (ABSET) wait, as the carve says, and unlike a SET wait (TQ2) |

The calls from an RT program return to the next instruction (no skip) in every step above.

What this means for ndmonlib: SET, ABSET, INTV, ABORT and PRIOR from an RT program do what the carve says. With
separate CPUs in sintranx, two programs started on the same tick run side by side, while SINTRAN runs the higher
priority one first (table 4c).

### 4f. Can LIST-TIME-QUEUE show every timed wait? (analysis asked by Ronny, 2026-12-20)

Ronny's aim: in sintranx, LIST-TIME-QUEUE shows every program that waits for a time - background programs
of every terminal, RT programs, servers such as UEXPS, ND-100 and ND-500 alike - although each runs on its
own CPU. His decision of the same day: HOLD goes into the queue, and where the host has no 20 ms tick
(nd100x, nd500x) ndmonlib keeps its own.

**What the code has today** (read in ndmonlib 75f0ce4, nd100x, nd500x and sintranx, 2026-12-20):

- **One queue per process.** `mon_system()` returns one `static MonSystem s_system` (ndmonlib
  `src/support/mon_session.c`), and the queue is its field `timeq`. In sintranx every program, ND-100 or
  ND-500, any terminal, runs its monitor calls in that one process, so all of them can reach the one queue.
- **UEXPS and the other RT programs that sintranx runs** run as real ND-100 code through ndmonlib, so their
  calls take the same path as any RT program's.
- **Only SET, INTV and ABSET-style starts are in the queue now.** These timed waits are NOT in it. Each waits on
  the host clock on the program's own thread:

| Wait | Where | Who uses it |
|---|---|---|
| 104B HOLD of an RT program | `mon_104B_SuspendProgram.c`, `mon_clock_hold_call_cut` | RT programs (UEXPS waits so) |
| 104B HOLD of a background program | the same file, `mon_clock_hold_call_typed_or_restart` | background programs of every terminal, ND-100 and ND-500 |
| 267B TimeOut | `mon_267B_TimeOut.c`, `mon_clock_hold_call_until` | background programs |
| the HOLD command given through 70B | `mon_command.c`, `hold_wait` | background programs |

- **Waits that are not monitor calls.** Several sintranx threads wait with a host timeout: TAD, the
  links, the console, ssh (`src/net/*.c`, `src/tad/tad.c`, `src/app/console.c`). They are parts of sintranx
  written in C, not SINTRAN programs, so they have nothing to show. On real SINTRAN the matching work is done
  by RT programs that LIST-TIME-QUEUE does show: run TQ4 listed RTSLI, TIMRT, MTSERV, BOPCOM, PROMAN,
  NKNAME, BPTMP, XMFIDO and NKSERV. sintranx shows them only if it runs those programs.
- **How SINTRAN lists a background program that waits: measured, run TQ6 (2026-12-20, lane 2).**
  - Terminal 2 (telnet terminal 39) ran `tools/image/nd100-probes/TQH.MAC`: 104B HOLD 20 s, then 267B TimeOut
    20 s. After that it typed the HOLD command `HOLD 20,2`. Terminal 1 gave LIST-TIME-QUEUE now and then.
  - The program showed as `BAK02`, its background RT name, among SINTRAN's own nine programs. It was listed 3 s
    into the 104B and 23 s in, and 3 s into the HOLD command; it was gone after them.
  - At 23 s, by the probe's timing, the program was in 267B. Terminal 2's log has the letters H, T, E in order
    but no times, so that the 23 s list fell inside the 267B is NOT VALIDATED by a time stamp.
- **Built 2026-12-20** (ndmonlib 2bce46b, Ronny's choice (a)): 104B, 267B and the HOLD command wait in the
  queue, as section 4f's option (a) describes. LIST-TIME-QUEUE was built the same day (ndmonlib 91e8216) from the raw console bytes of a second TQ6 run: CR LF, each name and CR LF in the order due, then CR LF, no padding. A run that ends while it waits, also one the host stops, now leaves the queue.

**Ronny's understanding, checked against nd100x's code.** "nd100x with ndmonlib is one CPU, even with several
users connected, so the list works there." This holds only in part:

- nd100x uses ndmonlib **only in shell mode**. `src/ndmon/nd100x_ndmon.c` says so, and sets the MON handler
  only there; in normal running, MON goes to level 14 and SINTRAN handles it.
- **In shell mode** nd100x runs one program on one console. The shell has no log-in
  (`nd100x_shell.c`: "this shell has no log-in"), so there are never several users. nd500x's shell is the
  same: one console, local or one telnet client.
- **With real SINTRAN booted**, nd100x is one CPU with many users, and LIST-TIME-QUEUE is SINTRAN's own. It is
  right there, but ndmonlib takes no part.

So no multi-user case uses ndmonlib's queue outside sintranx. In nd100x and nd500x the queue holds at most
the one running program, and that program's own waits are what its tick must end.

**Options for the gaps:**

- (a) (recommended) **One kind of queue entry for "a program waits until tick N", for any program.**
  - The entry names the RT program, or the session and its background program.
  - 104B (RT and background), 267B and the HOLD command put an entry in, then wait on ndmonlib's wake
    signal. The queue's tick marks the entry due and wakes them.
  - An XMSG message to an armed port, a typed byte or ESCAPE still ends the wait early, and removes the entry.
  - Where the host gives no tick (nd100x, nd500x), the waiting call steps the queue itself from the host
    clock, 20 ms at a time. It is the only program, and it is already inside ndmonlib on its own thread, so
    no extra thread and no lock is needed.
  - LIST-TIME-QUEUE then reads the queue and shows everything in it.
  - Cost: three handlers change, and 267B's and the HOLD command's queue behaviour on SINTRAN must each be
    measured first (NOT VALIDATED that SINTRAN puts them in the queue; the carve or a lane-2 probe says).
- (b) Keep each wait on the host clock, and have LIST-TIME-QUEUE also walk every session for programs that
  wait. Less work, but setting the clock and the tick still do not touch those waits, unlike SINTRAN.
- (c) A separate ndmonlib timer thread for nd100x and nd500x. Not recommended: it would change MonSystem
  while the program's thread is inside a handler, and that needs a lock that nothing else in these two
  emulators takes.

The C threads of sintranx (TAD, links, console) stay out of the list in every option. Showing SINTRAN's own
RT programs (XMFIDO, NKSERV and the rest) is the separate work of running them (plan page question 2).

### 4c. Where ndmonlib's queue, and separate CPUs, could differ from SINTRAN

Ronny's decision (2026-12-19): one time queue in ndmonlib, only for waking, stepped by sintranx's
20 ms tick, with each program still on its own CPU and host thread. Every case where the result can
differ from SINTRAN:

| Case | SINTRAN | ndmonlib with the queue | Can a program see it? |
|---|---|---|---|
| Who runs after a wake-up | one CPU: the highest priority in the execution queue runs, the rest wait | every woken program runs at once on its own CPU; priority decides nothing | yes, when two programs share data without a lock and rely on priority to keep out of each other's way |
| Two programs due on the same tick | started in queue order, then run one at a time by priority | started in queue order (the same), then run side by side | as above |
| A low-priority program while a high one runs | does not run until the high one waits | runs | a program that busy-waits on a flag another sets: on SINTRAN it can stop the lower one for good; here it does not |
| Shared memory, RT common, a TCP/IP library (talk outside XMSG) | one CPU, so a sequence of instructions between two MON calls is never cut by another RT program of lower or equal priority; a higher one can cut in only on an interrupt | two programs can run the same instructions at the same moment on two host threads | **yes**: any read-change-write of a shared word with no MON call between can mix. Not checked which programs do this (NOT VALIDATED); the TCP/IP library and RT common users are the first to read |
| Time of a wake-up | on the tick at or after the due time | the same tick rule (20 ms host tick) | no, within a tick |
| CPU time per tick (114B, the slicer) | sampled per tick from the program the clock interrupted | instructions run over the CPU's rate | only in the numbers printed (section 2) |
| A late tick | KALDR catches up one tick at a time | `run_clock` catches up one tick at a time | no |
| CLADJ / host clock jump | moves the clock-time (ABSET) waits only | the same rule, for CLADJ and for a host calendar jump | a jump of the host clock is new: SINTRAN's calendar never jumps by itself |
| Tie order of equal due times | not measured | first in, first out | NOT VALIDATED |

- Where an INTV program gets its next `DTIME` (ICLK leaves it in the queue; RTENT's tail not read).
- The tie order of equal `DTIME`s in `TTIMQ`.
- `500HI` and `CLXMS` (ND-500 and XMSG clock work on each tick).
- What UPDAT does to programs waiting for a clock time.
