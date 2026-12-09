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
