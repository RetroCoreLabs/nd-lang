# The "SINTRAN III Deep Dive" guide against sintranx and ndmonlib (2026-12-19)

Asked by Ronny: "for the sintranx architecture - there is probably a lot to learn from this document -
please analyse it and see if we should do something with the architecture so we support things
correct."

The guide: NDInsight `Operations/SINTRAN/SINTRAN-Deep-Dive-Guide.md` (version 2.0, 2025-11-18). It is
read in full. It is almost all diagrams with no sources, and parts of it are plainly made up (section
1). **This page only proposes. Nothing has been changed, moved or removed (rule 0d); Ronny decides.**

What was read: sintranx `e1356e9`, ndmonlib `058c7e6`, nd100x `b0dcf0c` (WSL `~/repos/...`); NDInsight
L07 carve and NPL source; sintranx `src/docs/plan-scheduler.md` and `os-design.md` (through a helper
read, see tags).

Tags: **[V]** read by this lane in carved L07 bytes; **[C]** read by this lane in our code;
**[A]** read in our code by a helper reader, file and line given, not re-read line by line by this
lane; **[P]** an earlier NDInsight carve document (named), not re-checked; **NOT VALIDATED** for
everything else.

## 1. What the guide gets wrong (checked)

Before using the guide for design, these claims are contradicted by the carve:

| Guide says | The carve says | Tag |
|---|---|---|
| Level 3 = "SINTRAN Monitor: kernel, segment management, file system" | Level 2 is the monitor level (the scheduler `STUPR` runs there); level 3 is segment administration (paging and swapping) | [P] NDInsight `tools/sintran-segment-carver/LEVELS-AND-PAGE-TABLES.md` |
| Level 13 = real-time clock only | Level 13 also runs the HDLC drivers; level 12 also carries the ND-500 communication | [P] same |
| Four page tables PT0-PT3 (SINTRAN, RT, background, special) | 16 page tables with their own jobs (UPITN, UPITA, FPIT, 5PIT, RPIT, SPIT, MPIT, IPIT, ...); a program brings its own two | [P] same |
| RTSLI runs on every clock interrupt and swaps background priorities (10 to 5 and back) | RTSLI is an RT program started every 25 ticks (500 ms) from the time queue; it walks each program along a chain of priorities (60B, 55B, 44B, 40B, 30B, 24B, ...) by the CPU ticks it has used | [V] ENT13 bytes below; [P] NDInsight `.../re/RTSLI/README.md` |
| RT priority bands: background 1-10, batch 11-50, user RT 51-100, system 101-150, critical 151-200 | A background program is generated with priority 100B (64); RTSLI itself has 200B (128); the slicer moves background programs between 20B and 60B | [P] RTSLI README section 1-2 |
| The clock is 100-200 Hz, slices every 0.02 s | The tick is 20 ms (50 a second); the slice unit `TSLTU` is 12 ticks | [P] RTSLI README section 2; 50 a second also measured for 11B (ndmonlib `mon_clock.c:245-253`, nd-lang probe MC29) |
| 16-bit page table entry, bits 15-11 FPM/WPM/RPM/WIP/AIP, bits 10-0 the page | nd100x models a 32-bit entry with WIP in bit 28 and PGU in bit 27 (`src/cpu/cpu_types.h:101-102`); the guide's layout is NOT VALIDATED and should not be used | [C] |
| Monitor calls go through level 14 to "level 3" | `MON n` enters `ENT14`, then a level switch to the monitor (`MFELL` -> `CALLP`), then the worker runs on level 1 or 4 in the page table that `MPPTA` names | [P] sintran-carving dispatch model (byte-verified 2026-07-13) |
| HDLC service-program commands (`SET-HDLC-PARAMETERS`, `LIST-HDLC-STATUS`, `XMSG-SERVICE-PROGRAM ... ADD-ROUTE`, `CREATE-TAD-POOL`, `XTRACE` output) | not found in any carve or manual by this lane; they read as invented | NOT VALIDATED |

What the guide gets right in outline and matches the carve: levels 14 (internal interrupts), 13
(clock), 12/11/10 (input, mass storage, output), 5 (XMSG), 4 (INBT/OUTBT), 1 (RT programs), 0 (idle);
RT programs run until they wait or a higher priority comes; background programs are RT programs
(BAKnn) that a time slicer moves; the ND-100 does all input and output for the ND-500.

## 2. Each mechanism: SINTRAN, and what sintranx has

"HAS" = like SINTRAN, "DIFFERENT" = done another way, "MISSING" = not there. Paths: `sx/` = sintranx
`src/`, `nd100x/` = nd100x `src/`, others = ndmonlib.

| Mechanism | In SINTRAN | sintranx / ndmonlib today | Tag |
|---|---|---|---|
| Interrupt levels | 16 levels, each its own registers; drivers on 10-13, monitor on 2, programs on 1 | **MISSING by design.** Each program has its own CPU with no devices and no clock pulse, on level 0 with interrupts off (`sx/subsys/nd100/nd100.c:15-20`). Page faults and protect violations go to a host "level 14 routine" (`nd100x/ndmon/nd100_run.c:533-560`) | [C] nd100.c; [A] nd100_run.c |
| Monitor-call path | `MON` -> level 14 -> monitor level -> worker on level 1/4 | **DIFFERENT.** `MON` stops the CPU; `mon_handler` (`sx/subsys/nd100/nd100.c:171-185`) queues the call to the one kernel thread (`sx_kernel_call`), which runs `mon_dispatch` (`src/core/mon_dispatch.c:180-295`). A call that is not built stops the program by name | [A] |
| ND-500 calls | ND-500 -> 5MPM message -> level 12 -> ND-100 twin program | **DIFFERENT.** The ND-500 program's MON goes straight to the kernel thread (`sx/subsys/nd500/nd500.c:60`); no 5MPM, no swapper; 60B answers only measured functions (`src/handlers/mon_60B_N500M.c`) | [A] |
| RT descriptions | 26B-word records in SINTRAN memory | **HAS (own table).** `include/ndmon/mon_rt.h`; states only PASSIVE and IN TIME QUEUE (`:69-74`), saved to RT-LOADER.json | [C] states |
| Execution queue and priorities | ready programs in priority order; the highest runs; the monitor level picks (`STUPR`) | **MISSING.** RT runs the program at once on its own host thread (`sx/subsys/nd100/nd100.c:821`); one host thread per terminal (`sx/app/main.c:599`) and per program (`sx/subsys/program.c:328`). No priority decides anything. Planned: sintranx `src/docs/plan-scheduler.md` (CPU token, `mon_sched.c`, steps S1-S13; not built) | [A] |
| RT monitor calls | 100B RT, 101B SET, 102B ABSET, 103B INTV, 104B HOLD, 105B ABORT, 106B, 110B PRIOR, 135B RTWT, 136B RTON | 100B always error 1013B (`src/handlers/mon_100B_StartRTProgram.c:24-28`, the ND-500 answer); 101B, 103B, 110B are TODO stubs [C]; 102B, 106B, 107B, 126B, 127B, 130B stubs [A]; 104B and 267B a host wait on the program's thread; 135B only as an XMSG wake-up [A] | [C]/[A] |
| Time slicer RTSLI | priority chains by CPU ticks, every 500 ms | **HAS as records only.** `src/support/mon_slicer.c` holds the carved tables; the kernel thread ticks every 20 ms (`sx/run/run.c:477-483, 519`); the result is printed by LIST-RT-PROGRAMS but does not choose who runs | [C] tick; [A] rest |
| Time manager | level-13 tick, calendar, time queue | **DIFFERENT: host time.** See the time-manager page (`docs/time-manager-host-time-2026-12-19.md`). The time queue is MISSING | [V]/[C] |
| Segments, page tables | segments in SEGFIL, page tables per program, PITs 0-15 | **DIFFERENT.** Each program has private memory with real ND-100 page tables 1 and 2 (`nd100x/ndmon/nd100_run.c:123-163, 230-323`); reentrant segments in SEGMENTS.JSON with copy on write (`include/ndmon/mon_segments.h`, `nd100_run.c:533-537`) | [A] |
| Swapping and demand paging | level-3 segment administration | **MISSING.** 115B, 116B, 157B, 160B, 164B are stubs | [A] |
| Physical memory | one memory, free-page list, shared by all programs and the ND-500 | **MISSING.** Private memory per CPU (`ND100X_CPU_LOCAL`); no free-page pool, no memory shared between CPUs. See nd-lang `docs/measurements/shared-memory-architecture-2026-12-18.md` | [C] nd100.c:18 |
| Terminals, background program | BAKnn RT program per terminal, command processor in S3CP | **DIFFERENT.** BAKnn are fixed records at SINTRAN's addresses (`src/support/mon_session.c:26-29`); the background is a host shell thread; commands in `src/support/mon_command_line.c` | [A] |
| File system | S3FS on the disc | **DIFFERENT: host folder** with `.xat` side files (`src/support/mon_file_table.c`, `mon_path.c`, `mon_xat.c`, `mon_file_rights.c`) | [A] |
| XMSG / COSMOS | XMSG kernel on level 5, XROUT, COSMOS RT programs | **HAS, partly.** `src/support/mon_xmsg.c`, `mon_xrout.c`, `src/net/mon_xmsg_net.c`; COSMOS FA `src/cosmos/`, `sx/cosmos/fa.c`, TAD `sx/tad/tad.c`. How complete: NOT VALIDATED | [A] |
| Spooling | spooling queues and printer RT programs | **MISSING.** 240B a stub [C]; APPEND-SPOOLING-FILE refuses "the spooling queue is not built" (`mon_command_line.c:975-1006`) [A] | |
| Batch | batch processors BCHnn (time-sliced class 1) | **HAS, simplified.** `src/support/mon_batch.c`; one hidden-console host thread per batch process (`sx/shell/batch.c`) | [A] |
| Error handling | RTERR program, ERRFATAL stop and dump | program level HAS ("ERROR nn AT ...", `src/support/mon_illegal_call.c`; dumps `mon_dump.c`); whole-system crash dump MISSING (sintranx `src/docs/plan-crash-dump.md` open) | [A] |
| Monitoring and accounting | RT-PROGRAM-LOG, HISTOGRAM, accounting on each tick | WHO-IS-ON, TIME-USED, TERMINAL-STATUS, LIST-RT-PROGRAMS, RT account commands exist; LIST-EXECUTION-QUEUE, LIST-TIME-QUEUE, PRIOR, SET, ABSET, INTV only in the command table with no handler; RT-PROGRAM-LOG not found | [A] |

## 2a. SINTRAN's own RT programs (DUMMY and the rest) and the monitor calls that look for them

Added at Ronny's request: the guide's list of system RT programs (DUMMY, STSIN, RWRTxx, TIMRT, RTERR,
FIXRT, BAKxx, BCHxx, XROUT) explains why monitor calls expect to find them.

### What the carve shows [V] (L07 `044-S3IDPIT`, load `004000B`; addresses from SYMBOL-1/2-LIST)

- **All RT descriptions are one array** of 26B-word records from `RTSTA` to `RTEND`. The cell `004020B`
  holds `012071B` (= DUMMY) and the cell `004323B` holds `031041B`: room for 348 records. The first ones
  are SINTRAN's own programs, then the background programs (BAK01 at `023337B`), the batch processors
  (BCH01 at `030505B`), and the RT LOADER's programs are put in free records.
- **The number of a program is its place in that array**: (address - `RTSTA`) / 26B. DUMMY is 0, STSIN 1,
  RTERR 2, TIMRT 4, BPTMP 7, RTSLI 10B, XROUT 70B, BAK01 331B, BCH01 522B. SINTRAN uses that number as an
  index: ENT13 and 114B TUSED find a program's CPU-time record by it (time-manager page 1.2, 1.5), and
  XMSG gives it back as the owner of a port (XFM2P: BAK01 gives 331B, measured on lane 2, ndmonlib
  `src/handlers/mon_200B_XMSGFunction.c:555-570`).
- The records as generated (word 1 status, words 2-3 priority, word 10B start address):

  | Program | Address | Priority | Start | What it is |
  |---|---|---|---|---|
  | DUMMY | 012071B | 0 | 040441B | the idle program: priority 0, so it runs when nothing else is ready. Lane 2 lists it ACTIVE with START ADDRESS 40441B, P 040442B (ndmonlib `include/ndmon/mon_session.h:606-609`), which matches word 10B of the bytes |
  | STSIN | 012117B | 377B | 006101B | start-up program; lane 2 lists START ADDRESS 6101B, segments 27B and 5B (match words 10B-12B) |
  | RTERR | 012145B | 100B | 030054B | the error program (guide: logs errors). What it does: NOT VALIDATED |
  | TIMRT | 012221B | 200B | 043526B | guide: device time-outs. NOT VALIDATED |
  | BPTMP | 012323B | 77B | 072424B | started every 15 s by INTV (RTSLI README section 5) |
  | RTSLI | 012351B | 200B | 042107B | the time slicer (time-manager page 1.6) |
  | XROUT | 014411B | 100B | - | XMSG routing; segments 77B, 76B |
  | BAK01, BCH01 | 023337B, 030505B | 100B | 042105B | a terminal's background program, a batch processor |

### Which calls look them up, and why

| Call or command | What it needs from the table | Tag |
|---|---|---|
| 151B GetRTAddress | a name gives the RT description's address: DUMMY 012071B, DMASRV 014773B, BAK01 023337B; unknown 177777B | lane 2, nd-lang `docs/measurements/moncall-151b-122b-343b-nd100-2026-12-11.md` [P] |
| 100B RT, 101B-103B, 105B ABORT, 106B, 110B PRIOR, 126B-130B, 136B/137B | take an RT description address (usually from 151B) and change that program's queue state | YAMLs in ndmonlib `metadata/calls/`; NOT VALIDATED one by one |
| 200B XMSG (XFM2P and others) | the RT number of a port's owner | [P] ndmonlib comment above, measured |
| 114B TUSED, ENT13, RTSLI | the CPU-time record by RT number | [V] |
| LIST-RT-PROGRAMS, LIST-RT-DESCRIPTION, RT, ABORT | walk the array or find by name; `RT DUMMY` and `RT 12071` printed nothing on lane 2 | [P] ndmonlib `mon_command_line.c:2522-2526` |

A program that looks up DUMMY (or any system program) by name and then uses the address - to compare
with another RT description, to compute a number, or to start, stop or change it - only gets a real
answer when the address and the record are SINTRAN's.

### What ndmonlib and sintranx have today [C]

- `MonSystem.background_rt[]`: the terminals' background programs BAKnn at their SINTRAN addresses
  (`include/ndmon/mon_session.h`, `src/support/mon_session.c` up to line 192), priority 100B as generated.
- `MonSystem.sintran_rt[]`: **two** of SINTRAN's own programs, DUMMY 012071B and STSIN 012117B, address
  and name only; "their words are not kept: 27B of them is not measured" (`mon_session.c:194-213`). Added
  one at a time as each is measured (owner decision 2026-12-18, quoted in that comment).
- The RT LOADER's programs live in ndmonlib's own table (`include/ndmon/mon_rt.h`) with ndmonlib's own
  addresses, "not SINTRAN's" (`src/handlers/mon_151B_GetRTAddress.c:21`).
- 151B answers from all three lists; any other system program (DMASRV, RTERR, XROUT, ...) gives 177777B,
  where lane 2 gives an address.

### Decided 2026-12-19 (Ronny): fill the table from the carve

Ronny's decision, relayed by the coordinating session: build one RT description table laid out like
SINTRAN's, with every system RT program at its real address and the values copied from the carved
image; any behaviour behind a program still stops by name until it is measured. This replaces the
"one at a time as measured" rule of 2026-12-18 for the table's contents. The question in item 1 below
is answered by this.

The design:

- **Where:** ndmonlib, in `MonSystem` (it replaces `sintran_rt[]` and takes in `background_rt[]` and the
  RT LOADER's records, which then get real addresses). Built test-first, as its own step after this
  lane's round 2, coordinated with the MON lane that is moving code in ndmonlib now.
- **Shape:** an array of 348 records of 26B words, record n at `012071B + 26B x n`, `RTSTA` = 012071B,
  `RTEND` = 031041B (the cells 004020B and 004323B of `044-S3IDPIT`). A program's number is its index.
- **Contents:** generated once from the carve into a C table with a check script (like ndmonlib's other
  generated tables): every record's 26B words as they are in `044-S3IDPIT` (L07), and its name from
  the L07 symbol lists. The generator names the carve file and its hash; a test re-reads it.
- **Who writes what:** the words SINTRAN changes at run time (status, actual priority, queue links,
  time) are changed only by the handlers that are built (100B-110B, 136B/137B, the slicer, log-in);
  the generated words are the start values.
- **Behaviour:** starting, stopping or waiting for a system program whose job is not built stops by
  name (as every unbuilt call does). DUMMY is "always ready, priority 0" from the carve and needs no
  code. RTSLI already has its job (`mon_slicer.c`).
- **RT LOADER programs:** put in free records (the first record whose name word is 0 after the system
  programs; which records SINTRAN's RT loader picks is to be measured on lane 2 before relying on it).
- **Tests first:** 151B gives the lane-2 addresses (DUMMY 012071B, DMASRV 014773B, BAK01 023337B); the
  number of BAK01 is 331B; every record's generated words equal the carve; LIST-RT-DESCRIPTION DUMMY and
  STSIN print what lane 2 printed (ndmonlib `mon_session.h:606-609`).

### Built 2026-12-19 (ndmonlib 1effbf6, 90a827e, 1ce2168)

What was built, and where it differs from the design above:

- **The table:** `include/ndmon/mon_rt_table.h`, lookups in `src/support/mon_rt_table.c`, and the
  table itself in `src/support/mon_rt_table_gen.c`. It is made by `tools/gen_rt_table.py`; ctest
  `rt_table_check` runs it with `--check`. The output names the SHA-256 of each input file.
- **348 places, 198 named:**
  - 106 names come from the carved RT file `010-S3RTFIL`. Its records hold the full names, up to
    7 characters (XTRACE, MTSERV, RWRT10).
  - 92 come from `SYMBOL-2-LIST`: BAK35-BK121 and BCH06-BCH10. The RT file of neither pack lists
    them.
  - `SYMBOL-1-LIST` is not used. Its code labels have the same values as some RT addresses
    (GETOL = 026677B, the place of BAK81).
  - The symbol lists cut names to 5 characters, and not always by keeping the first five:
    RWRT10 appears there as RWR10.
- **Correction to "Tests first" above:** DMASRV is not a generated program. In the RT file of the
  lane-2 pack (`(SYSTEM)RTFIL:DATA`), DMASRV, DMAFR and DMATO come after a gap that follows the
  generated records, so the RT LOADER added them. On the carved pack, the same place 014773B holds
  XFTRAD. The two packs' `044-S3IDPIT` records differ only in those RT LOADER places and in one word
  of COSPO. So 151B DMASRV gives 177777B in ndmonlib until something RT-loads it. The tests check
  RTERR 012145B, TIMRT 012221B, XROUT 014411B and BCH01 030505B instead; lane 2's LIST-RT-PROGRAMS
  printed those addresses.
- **Not built yet:**
  - `background_rt[]` and the RT LOADER's records still live where they did.
  - LIST-RT-DESCRIPTION does not read the table.
  - Word 20B (the record's own address) is 0 in 8 of the generated records (DIMWD, NKSERV, NKNAME,
    PROMAN, EVMESG, BOPCOM, MTSERV, RTREC). The generator copies them as they are. Why they are 0 is
    NOT VALIDATED.

### What sintranx must provide so these calls give real answers (proposal)

1. **One RT description table laid out as SINTRAN's**: records at `RTSTA` + 26B x number for all 348
   places, the first ones filled with SINTRAN's own programs (names, addresses and the generated words
   are in the carve above, so they need not wait for a lane-2 measurement each), BAKnn and BCHnn at their
   places, and RT LOADER programs put in free places so their addresses and numbers are real too.
   Decided 2026-12-19: filled from the carve (the design above).
2. **A state for each record that the queues of section 3 item 1 use** (DUMMY always ready at
   priority 0, the rest passive or waiting), so 100B-110B, 136B/137B and the LIST commands read and
   change one thing.
3. **What starting a system program means.** SINTRAN's own programs are SINTRAN code; sintranx has none
   to run. For each one, either a host routine that does its job (RTSLI already has one, `mon_slicer.c`),
   or a refusal by name. Which programs a real program actually starts or waits for is not known: to
   measure on lane 2 before any is built.

## 3. Architecture changes the guide points at, ranked by what they unblock

All are proposals. Costs are this lane's estimate (NOT VALIDATED as numbers).

1. **A time queue and an execution queue inside ndmonlib, run on the kernel thread** (the plan exists:
   sintranx `src/docs/plan-scheduler.md`, `mon_sched.c`, not built).
   - Broken today: 101B SET, 102B ABSET, 103B INTV, 106B, 110B PRIOR are stubs; RT programs that a
     LOAD-MODE or a user starts "every N seconds" or "at 08.00" cannot run; LIST-TIME-QUEUE and
     LIST-EXECUTION-QUEUE have no handler; a waiting RT program shows IN TIME QUEUE but nothing holds it.
   - The kernel thread already has a catching-up 20 ms tick (`sx/kernel/kernel.c` `run_clock`), so the
     queue needs no new clock: one more step per tick, as SINTRAN's ICLK (time-manager page 1.3).
   - Cost: medium. The queue itself is small; the work is that "start" must become "put in the
     execution queue", which touches how sintranx starts program threads.
2. **Let priority decide who runs (the CPU token of plan-scheduler.md)**.
   - Broken today: priority, PRIOR and the RTSLI chains only change what is printed. An RT program at
     priority 200 cannot hold back a background program; a busy program on one terminal is not slowed
     for an interactive one. Today the host's thread scheduler decides.
   - Cost: high. Every program thread must ask for and give back the token at each MON call and at a
     slice end; deadlocks to design out. It also changes timing that tests now see.
   - Depends on 1.
3. **Spooling queues** (240B APPEND-SPOOLING, APPEND-SPOOLING-FILE, printer RT programs).
   - Broken today: any program or user that prints through a spooling queue.
   - Cost: low to medium; independent of 1 and 2.
4. **One physical memory with a free-page pool, shared by the CPUs** (nd-lang
   `docs/measurements/shared-memory-architecture-2026-12-18.md` and `free-page-architecture-2026-12-18.md`).
   - Broken today: RTCOMMON, shared segments seen by more than one program at once, and anything that
     counts free pages.
   - Cost: high; touches nd100x's memory model.
5. **A system-level error path** (RTERR, ERRFATAL-style stop with a dump; `plan-crash-dump.md`).
   - Broken today: a fault inside the kernel thread has no SINTRAN-like report.
   - Cost: medium.
6. **RT-PROGRAM-LOG / HISTOGRAM style monitoring.**
   - Nice to have; it would read the queue of 1 and the CPU counts. Cost: low after 1.

Not proposed: interrupt levels for program CPUs, a 5MPM/swapper path, or a disc file system. The guide
describes them, but sintranx's design replaces them on purpose (os-design.md: one ndmonlib core, one
kernel thread, host files), and nothing found here needs them.

## 4. Open

- The HDLC/XMSG/COSMOS command examples of the guide: checked against no manual yet.
- Items marked [A] are read once by a helper; re-read before any is used to write code.
