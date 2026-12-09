# RTSLI, the ND-100 time slicer, on lane 2 (2026-12-09)

Measured 2026-12-09 by an AI session on lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a
private copy of the lane-2 pack (`tools/image/lane2-commands.sh`, `--pipe`, no telnet port), user SYSTEM on
terminal 1. No real ND hardware. The slicer's code and tables are carved in NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/RTSLI/README.md`; the numbers below are read against it.

## 1. What was typed

Six times `LIST-RT-PROGRAMS TERMINAL`, then ESCAPE, then three times `LIST-RT-PROGRAMS TERMINAL` (each line typed
after the `@` of the one before). Each list shows SYSTEM's background program BAK01 while it runs the command.

## 2. What lane 2 printed (BAK01's line, PRIOR column)

| Sample | Before it | BAK01 PRIOR | Octal | Slicer element (class 0) |
|---|---|---|---|---|
| 1 | log-in | 45 | 55B | 1 |
| 2 | | 36 | 44B | 2 |
| 3 | | 36 | 44B | 2 |
| 4 | | 32 | 40B | 3 |
| 5 | | 45 | 55B | 1 |
| 6 | | 36 | 44B | 2 |
| 7 | ESCAPE | 45 | 55B | 1 |
| 8 | | 36 | 44B | 2 |
| 9 | | 36 | 44B | 2 |

Every sample: RTSLI `12351B 128 PASSIVE 42332B` with T.LEFT 0 and INTERV 0; TIMRT `128 PASSIVE 43673B 0 1`;
BCH01 (the batch process, idle) `16 IO-WAIT`, 16 = 20B = element 10 of class 1 (batch). The other BAKnn: 64.
The bak corpus runs of the same day (sintranx `src/tests/bak-corpus/fourth.expected/03.out`) printed BAK01 48 (60B,
element 0) and BCH01 37 (45B, element 7) and 16.

## 3. What this shows, against the carve

- **The chain.** 60B, 55B, 44B, 40B are elements 0, 1, 2, 3 of class 0, in the order the carved `TSLNE` gives
  (0 -> 1 -> 2 -> 3). A background program walks down the chain while it uses CPU time.
- **The break limit is 40B, as the L07 bytes say, not the Tuning Guide's 44B.** Every typed line ends with
  RETURN, a break character. After sample 4 (priority 40B) the next line brought BAK01 back to 55B: break priority
  (`TSLBR[0]` = element 1). After samples 2, 6 and 8 (44B) the next line did NOT: the priority stayed 44B. With a
  limit of 44B, those three would have gone back to 55B too. `TSLLO` = 40B (006637B in 044-S3IDPIT) holds.
- **Escape.** After ESCAPE the first sample showed 55B, not 60B. Element 0 lasts one slicer unit (12 ticks, 240 ms);
  printing the whole list takes longer than that, so by the time BAK01 prints its own line it has moved on. The
  corpus run's 48 (60B) is the same element seen earlier. Not measured more closely: the priority cannot be
  sampled from another terminal with this tool.
- **RTSLI's INTERV 0.** S3CP starts RTSLI with `MON 103` (INTV) on the parameter list PARSL 146101B of S3ISYS:
  RTSLI, 25, 1 (unit 1 = basic time units of 20 ms), so every 500 ms, then `MON 100` (RT). LIST-RT-PROGRAMS prints
  INTERV in seconds: TIMRT (word 7 of its RT description 62B = 50 basic units = 1 s, in the source listing
  `s3vs-4.symb` line 737; that word 7 is the interval is not read in bytes) prints 1, BPTMP (15 seconds, unit 2) prints 15, RTSLI's 500 ms
  prints 0. That the column is whole seconds is read from these three lines only, not from the LRTPR code.

## 4. Not measured

- A separate CPU-bound program: the tool drives one terminal, so the samples are of BAK01 running LIST-RT-PROGRAMS,
  which is itself the CPU user.
- After log-out: a logged-out BAKnn cannot be listed from its own terminal; another terminal is needed.
- A break character in a program's input (only the command line's RETURN was used).

## 5. Read in the L07 bytes afterwards (2026-12-09)

Read by an AI session in NDInsight `re/RTSLI/README.md` section 3 (no lane-2 run):

- **CPU time.** The level-13 clock routine ENT13 (071153B, S3IMPIT) adds 1 to words 2-3 (CPUTI) of the slicer record of
  the RT description in CURPR on every 20 ms tick that interrupts level 1 or level 4. The record is GTSLT + 5 x the RT
  description's number, in bank GLTMB.
- **Break and escape bits.** The resident routines XSTBA/STBAC/TSTBA (005170B-005211B) set status bit 4 and
  XS5ES/S5ESC (005212B-005231B) set bit 3 of the RT description, each only when bit 2 (time-sliced) is set. Their
  callers are known by address only; which one is the terminal's break-character test is not read.

Still not measured: everything in section 4.

## 6. Two terminals: log-out, a CPU-bound program, input into a busy program (2026-12-09)

Measured by an AI session on lane 2 (same machine and private pack copy as section 1), now with a second terminal:
nd100x's telnet server on a private port, driven by `tools/image/lane2-term2.py` (`lane2-commands.sh` with
`LANE2_TELNET_PORT`; command file `tools/image/lane2-commands/RTS2.cmds`). Terminal 1 (console, BAK01) gave
`SET-AVAILABLE` first: without it the telnet terminal (SINTRAN's terminal 39, BAK02) answered `SYSTEM UNAVAILABLE`.
Both logged in as SYSTEM: `LIST-RT-PROGRAMS` answers `PROTECTED COMMAND` to an ordinary user. Two programs were
assembled and linked on lane 2 (`lane2-nd100.sh`, probes `tools/image/nd100-probes/SLCPU.MAC`, `SLBRK.MAC`) and put on
the pack: PSLCPU jumps to itself forever; PSLBRK reads one character (MON 1B) and then counts X up 65536 times 512
times, and again. PRIOR is printed in decimal; octal and the class-0 chain element (carve section 2) in brackets.

| Step | BAK01 (terminal 1) | BAK02 (terminal 2) |
|---|---|---|
| both logged in, terminal 1 lists | 45 (55B, 1) READY | 45 (55B, 1) IO-WAIT |
| terminal 2 lists | 45 IO-WAIT | 45 READY |
| terminal 1 LOGOUT, 2 s later | 45 PASSIVE, P 67416B | 36 (44B, 2) READY |
| 5 s later | 45 PASSIVE, P 67416B | 36 READY |
| terminal 1 logs in again | 48 (60B, 0) IO-WAIT | 45 READY |
| PSLCPU on terminal 2; terminal 1 lists every 3 s | 45, 45, 36, 36, 36 | 36, 24 (30B, 4), 24, 20 (24B, 5), 20 |
| then 10 s and 10 s later | 45, 36 | 20, 20 |
| ESCAPE on terminal 2 (USER BREAK AT 0B), at once and 20 s later | 36, 36 | 20 IO-WAIT, 20 IO-WAIT |
| PSLBRK on terminal 1, waiting for its character | 36 IO-WAIT, P 1B | 45 READY |
| 24 times `A` typed into PSLBRK; terminal 2 lists every 2 s | 32 (40B, 3), 24, 24, 20, 20, all READY | 36, 36, 36, 36, 45 |
| RETURN typed while PSLBRK still runs (on the `A`s); every 2 s | 20, 16 (20B, 6), 20 | 45, 36, 36 |
| ESCAPE on terminal 1 (USER BREAK AT 5B) | 20 IO-WAIT | 36 |

What this shows, against the carve (NDInsight `re/RTSLI/README.md`):

- **Log-out leaves the priority as it was.** BAK01 stayed 55B, PASSIVE, for at least 7 s after LOGOUT; it was not set
  back to the generated 100B (64). The next log-in gave 60B (element 0, escape priority), as log-in setting status
  bits 2 and 3 would ([S] OVFILL). Whether log-out takes the program out of the slicer's list is not seen: a PASSIVE
  program is skipped by the slicer either way (step 1 of the carve's section 4).
- **A CPU-bound program walks class 0's chain down to element 5 and stays there:** 44B, 30B, 30B, 24B, then 24B
  for at least 20 s more. 40B (element 3) and 20B (element 6, 4 units) fell between samples. The other terminal's
  BAK01, running only LIST-RT-PROGRAMS, stayed between 55B and 44B.
- **A program that waits keeps its priority.** After ESCAPE, BAK02 waited at the @ (IO-WAIT) at 24B for 20 s; BAK01
  after its ESCAPE likewise at 24B. Neither escape nor the wait brought it back up while it waited.
- **`A` into a program's input gave no break priority:** PSLBRK, reading one `A` per burst, walked 40B, 30B, 24B.
- **RETURN typed into the input of a program that was busy (not waiting for input) gave no break priority either,**
  although its priority (24B) was under the break limit 40B: it went on 24B, 20B, 24B. In section 2 a RETURN typed at
  the @ prompt (BAK01 waiting for input) did give 55B. The carve's break test (NDInsight README section 3, 055244B) sets
  the bit only when BRECHOFL bit 1 is set by the break-strategy test, which was not read; why the busy program's
  RETURN did not count is therefore not known.

Not measured: whether the slicer list entry is removed at log-out (no byte or output shows it), a RETURN into a program
that is waiting for its input, an idle machine over a long time.
