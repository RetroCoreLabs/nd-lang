# USER BREAK AT: which address SINTRAN III prints - carve, 2026-12-26

MON lane high. For ndmonlib BUGS M194. All numbers octal. Tags: **[V]** read in the L07 bytes or the
manual, **[I]** inferred, **[OPEN]** not read.

## The question

When ESCAPE breaks a program that waits in a monitor call, lane 2 prints:

| Call | Program | MON at | Lane 2 prints | sintranx prints |
|---|---|---|---|---|
| 104B | COS-XFTRA-E02 | 057162B | 57163B (after the MON) | 57162B |
| 104B | FTP-SERVER-C07 | 100064B | 100065B | 100064B |
| 267B | VISI-SERVER-A05 | 075275B | 75276B | 75275B |
| 104B | probe TAH | 5B | 6B | - |
| 1B | probe MR1E | 5B | 5B (the MON itself) | 5B |

(Lane 7's sort, round62-sort-2026-12-25.md section 4d; ndmonlib BUGS M194.) Why does 1B give the MON
and 104B/267B the word after it?

## Where the printed address comes from

Already carved (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/kernel-carving/TERMINAL-ESCAPE/README.md`
section 5) [V]:
- S3CP prints USER BREAK AT with word 0 (P) of the escape block ESCBL 144330 (S3CP 050135-050141).
- ESCER (S3CP 042354-042357) copies **word 25 of the terminal's input datafield** into ESCBL word 0,
  except for the two cases named there (CMDFF set; or COBST 0 and word 22 = 1 or 12).
- The manual calls word 25 DBABDR. ND-60.062.01 (NDInsight `Operations/SINTRAN/ND-60062-01D-EN SINTRAN III
  System Documentation.md`, section on the escape mechanism and Figure 4.4) says MESCAPE "will save the terminal
  RT-program's P-register in the terminal's datafield". Figure 4.4 has two branches: when the program is
  in an INBT/OUTBT transfer, "Reset I/O wait state. Stop I/O transfer on device. Save program's P-register on
  datafield"; otherwise it saves the P of the program as it stands [V manual text; the figure is a scan
  and its layout is partly lost].

So the printed address is the program's P as SINTRAN keeps it at the break.

## MON 1B: INBT on level 4 writes level 1's P into word 25 [V]

`GOTAB[1B]` = M1 071633B (026-S3IMPIT, byte-verified in `re/mon-analysis/1B-InByte/README.md`).

| Address (026-S3IMPIT) | Word | What it does |
|---|---|---|
| 071633 | 044033 `LDA 33` | A := pool word 071666 = **032471** (INBT, the level-4 byte-input routine) |
| 071634 | 124024 `JMP 24` | to 071660 |
| 071660 | 153442 `IRW 40 DP` | **level 4's P := A**: INBT runs on level 4, not on the program's level |
| 071661-071663 | `SAA 1`, `IRW 40 DS`, `SAA 20` | level 4's status := 1 |
| 071664 | 150306 `MST PID` | level 4 asked for |
| 071665 | 125014 `JMP I 14` | through 071701 = 072172, the level-14 exit to `WAIT` (072174) |

Level 1's P is not written on this path. INBT itself (025-S3IRPIT, base 032000):

| Address (025-S3IRPIT) | Word | What it does |
|---|---|---|
| 032530 | 153415 `IRW 10 DA` | the byte read: level 1's A := A |
| 032531 | 153612 `IRR 10 DP` | A := level 1's P |
| 032532 | 172401 `AAA 1` | A + 1 |
| 032533 | 153412 `IRW 10 DP` | level 1's P := A + 1 (the normal return of 1B is the skip: MON, `JMP ERROR`, `STA BYTE`, NDInsight 1B YAML example) |
| 032534 | 151000 `WAIT` | |
| 032572 | 135115 `JPL I 115` | through 032707 = 010376 **LOGPH** |
| 032573-032574 | `RADD CLD SA DB`, `RADD CLD SA DX` | B := X := the datafield |
| 032575 | 153612 `IRR 10 DP` | **A := level 1's P** |
| 032576 | 050112 `LDT 112` | T := word 032710 = **000025** |
| 032577 | 135112 `JPL I 112` | through 032711 = 004515 **XSTDF** (store A in datafield word T): **word 25 := level 1's P** |
| 032600 | 135112 `JPL I 112` | through 032712 = 032653 **CHBME** |

Names from SYMBOL-1-LIST L07: LOGPH=010376, XSTDF=004515, CHBME=032653, FINBT=032206 [S].

So in a 1B input wait the program's own P stays where the MON trap left it, and INBT copies it into
word 25 [V]. The good return adds 1 to that same P to reach the skip, so the P INBT sees is **the word
after the MON** [I from the arithmetic, the 1B skip form].

**Not explained yet [OPEN]:** lane 2 prints the MON's own address for 1B (probe MR1E: MON at 5B, USER
BREAK AT 5B), one less than the P INBT stores. Something takes 1 off between that store and the print.
The manual's own branch ("an INBT/OUTBT operation going on: reset I/O wait state, stop I/O transfer, save
program's P") is the place it would be: the I/O call is set to run again, with P back on the MON. That
MESCAPE does `P - 1` there is **GUESS, NOT VALIDATED**: MESCAPE's bytes are not read. The symbol list
has MESCA=033156 (026-S3IMPIT), but what is at 033156 (`BSET ZRO SSPTM`, `LDA 140`, three stores,
`JPL I 134` -> 033320) does not read as the routine of Figure 4.4 in the first 40 words, so 033156 may be
only the RT-program entry and the monitor routine may be elsewhere [OPEN].

## HOLD read in the right image, 2026-12-26 [V]

HOLD runs on level 1 in page table 10 (NDInsight `SINTRAN/OS/35-MON-CALL-LEVEL-AND-PAGE-TABLE.md`, row 104), and
page table 10 is **025-S3IRPIT**. The NDInsight folder `re/mon-analysis/104B-SuspendProgram` reads 040645 in
026-S3IMPIT, the wrong image: there 040645 is a ladder of `LDA`/`JMP` that ends in `EXIT`, not HOLD. In
025-S3IRPIT (base 032000):

| Address | Word | What it does |
|---|---|---|
| 040645 | 135036 `JPL I 36` | through 040703 = 000370 **GET2**: the two parameters |
| 040646-040651 | `LDA ,B 21`, `LDT ,B 20`, `SKP IF DT UEQ 0`, `JMP 20` | A, T := the two words; T = 0 -> 040671 |
| 040652 | `JPL I 32` | through 040704 = 041235 **CLCON** (the count in basic units) |
| 040653-040657 | `LDD I 32` (040705 = 004136 **ATIME**), add, `LDX I 30`, `STD ,X 4` | the wake time, now + count, into the RT description words 4-5 |
| 040660 | `JPL I 27` | through 040707 = 011144 **FTIMQ** (out of the time queue) |
| 040661-040663 | `LDA ,X 1`, `BSET ZRO 130 DA`, `STA ,X 1` | status bit 11 cleared |
| 040664-040667 | `BSKP ZRO 160 DA`; `JPL I 22` (040710 = 011100 **TTIMQ**, into the time queue); `JMP I 22` (040711 = 010323 **RETRT**) | into the time queue, then the normal return to the program |
| 040671-040702 | the T = 0 path: word 0 of the block not 0 -> FTIMQ; status bits 11, 12, 14 cleared; `JMP I 10` (040712 = 010341 **RET**) | |

Names from SYMBOL-1-LIST L07. There is **no write of the saved P** (`ZPREG`) in HOLD: the program goes
into the time queue and leaves through RETRT with its P where the monitor call left it, the word after the
MON (the same word ERROR 12 names for a bad time unit, ndmonlib 104B YAML). So the 104B half of the rule is
now read in the code: a sleeping program's P is the word after the MON, and MESCAPE stores it as it stands
(033374-033376).

## MON 267B (TimeOut) read, 2026-12-26 [V]

267B runs on level 1 in page table 10 (call-table page, row 267), so in 025-S3IRPIT, at 040713, straight after
HOLD and built the same way:

| Address | Word | What it does |
|---|---|---|
| 040713 | `JPL I 25` | through 040740 = 000370 **GET2**: the two parameters |
| 040714-040715 | `LDT ,B 20`, `LDA ,B 21` | T, A := the two words (the other order from HOLD) |
| 040716 | `JPL I 23` | through 040741 = 041235 **CLCON** |
| 040717-040723 | `LDD I 23` (040742 = 004136 **ATIME**), add, `LDX I 21` (040743 = 004007 **RTREF**), `STD ,X 4` | the wake time into the caller's RT description words 4-5 |
| 040724 | `JPL I 20` | through 040744 = 011144 **FTIMQ** |
| 040725-040730 | `LDA ,X 1`, `BSET ZRO 130 DA`, `BSET ONE 120 DA`, `STA ,X 1` | status bit 11 cleared, **bit 10 set** (HOLD clears 11 only) |
| 040731-040732 | `BSKP ONE 160 DA`, `JMP 4` | status bit 14 clear -> 040736 |
| 040733-040735 | `SAA -1`, `STA ,B 12`, `JMP 2` | bit 14 set: the result word := -1 (the manual's "scheduled for repeated"), then to 040737 |
| 040736 | `JPL I 7` | through 040745 = 011100 **TTIMQ**: into the time queue |
| 040737 | `JMP I 7` | through 040746 = 010323 **RETRT**: the normal return to the program |

Like HOLD, 267B **never writes the saved P**. The program waits in the time queue with its P on the word after
the MON, and MESCAPE stores that P as it stands. This matches VISI-SERVER-A05 on lane 2 (MON 267 at 075275B,
USER BREAK AT 75276B). What status bit 10 does (a typed byte ending the wait, as ndmonlib's 267B models from
MONTO) was not followed [OPEN].

So both halves of Q123's 104B/267B case now rest on code: the address SINTRAN prints is the word after the MON.

## Status bit 10 (5TMOUT): where it is tested, 2026-12-26 [V]

Bit 10 of RT description word 1 is **5TMOU** = 000012 in every symbol list (L07 SYMBOL-1-LIST, FILSYS, RTLO,
XMSG, N500), beside 5RWAI (15) and 5RTOF (16). The NPL revision never names it. In the L07 bytes it is set only
by 267B (040727 above). A scan of 025-S3IRPIT, 026-S3IMPIT and the resident common code for bit-10 tests after a
load of word 1 gives one reader, in the resident common code, inside **RTENT** 011647 (the activation of an
RT program):

| Address | Word | What it does |
|---|---|---|
| 011654-011656 | `LDA ,X 1`, `BSKP ZRO 110 DA`, `JMP 115` | status bit 9 set -> 011773 |
| 011657-011660 | `LDA ,X 13`, `JAF 110` | word 13 not 0 -> 011770 |
| 011661-011665 | clear bit 14; `BSKP ZRO 150 DA`; `JMP 44` | **bit 13 (5RWAIT) set -> 011731**: the program waits, restart it |
| 011731-011733 | `LDA ,X 1`, `BSET ZRO 150 DA`, `STA ,X 1` | bit 13 cleared |
| 011734-011735 | `BSKP ONE 120 DA`, `JMP 20` | **bit 10 (5TMOUT) clear -> 011755** (out of the time queue if in it, then on) |
| 011736-011743 | `LDA ,X 0`; 0 -> A := 0; else `JPL I 60` (012020 = 011144 **FTIMQ**), A := 1 | **bit 10 set**: out of the time queue; A := 1 if it was in it |
| 011744-011747 | `LDX ,X 25`, `STATX 3` | A into word 3 of the block RT word 25 points at: the result word, **1 "break restarted"** [I for the name] |
| 011750-011753 | `LDA ,X 1`, `BSET ZRO 120 DA`, `STA ,X 1` | bit 10 cleared |
| 011760 | `JPL I 41` (012021 = 010744 **TOEXQ**) | into the execution queue |

So in SINTRAN III a 267B wait ends early only through an **activation** of the program (RTENT) while it is
marked waiting (bit 13): the call then comes back with 1. Bit 10 is what makes that activation also take
the program out of the time queue and write the 1. Nothing here tests a typed byte. Who activates a terminal
program in a 267B wait when a byte is typed (the terminal driver's restart, `IORESTART` / CXRTACT in
MP-P2-TERM-DRIV, only for a program the driver sees as waiting for input), and where 267B sets bit 13, are
NOT READ.

## ndmonlib's 267B against MONTO and the other probes

Read in `src/handlers/mon_267B_TimeOut.c`. Every case it builds names a lane-2 probe:
- not armed (no 307B No Wait, or no 1B miss): a typed byte does not end the call (MONTO, (764B,1) with a line
  typed 3 s in); ESCAPE ends the program with a user break (M2TU; VISI-SERVER-A05 round 57);
- armed (307B No Wait on and a 1B that found no byte): the first byte typed ends it with A 1 (MONTO run 2,
  MONZN); after the early end and a byte read, the whole time (MONZB);
- the restart flag from an XMSG wake-up port: -1 at once, or 1 during the wait (MONZF, MONZG).

That fits the code above as far as it is read: MONTO's "armed" case is a program the terminal driver sees as
waiting for input (its 1B under No Wait), so a typed byte activates it through RTENT, and bit 10 gives the 1.
The fit is [I]: the link from the driver to RTENT for this program is not read.

**One case ndmonlib builds that no probe measured:** an ESCAPE typed during an **armed** 267B. The user-break
check runs at the start of every wait slice, before the armed logic, so it ends the program with USER BREAK.
M2TU and VISI-SERVER-A05 were not armed. Lane 2 may instead take the ESCAPE as the byte that ends the wait
(A 1), or as a break. This is a guess either way; it goes into ndmonlib BUGS (M68's open list) and is not
changed until measured.

## MON 104B / 267B: the wait is on the monitor level, P stays after the MON [I]

`MCTAB[104B]` = HOLD 040645B (026-S3IMPIT, `re/mon-analysis/104B-SuspendProgram/README.md`, byte-verified
dispatch). HOLD runs on the monitor level and puts the program in the time queue. Its own errors print
the word after the MON ("ERROR 12 AT 30" for a MON at 27B, ndmonlib 104B YAML), and it comes back at P+1.
Monitor-level calls that must run again after a wait back the saved P up themselves with `ZPREG-1=:ZPREG`
(NPL: RP-P2-SEGADM VENT 071701, RP-P2-MONCALLS 103211 / 104753 / 110234 / 112746, RP-P2-MSYSU 134021 "MARK
RESTART", RP-P2-TAD 116751 "REEXECUTE MONITOR CALL"). HOLD is not among them: it does not run again, it
ends [I: the HOLD body after 040663 was not read for a `ZPREG-1`]. So its saved P is the word after the
MON, and MESCAPE's "not in an I/O transfer" branch saves that [I].

## The rule, as far as read

USER BREAK AT prints the P that SINTRAN keeps for the program:
- a program held in an INBT/OUTBT transfer (1B, 2B on a terminal): the MON's own address. The P INBT
  stores is the word after the MON [V]; the step that takes 1 off is [OPEN];
- a program waiting on the monitor level in a call that does not run again (104B HOLD, 267B): the word
  after the MON [I, and it is what lane 2 shows in four cases].

It is the mechanism (where the program's P is when the break comes), not a +1 by call number.

## What sintranx and nd100x do today [V, code read]

- nd100x `src/ndmon/nd100_run.c` (the `at` line before `run_finish`): for every `ND100_RUN_USER_BREAK`,
  `at = gPC - 1`, with the comment "SINTRAN III prints the MON's own address".
- sintranx `src/subsys/nd100/nd100.c` `tell_end`: prints `USER BREAK AT` with `res->at`.
- ndmonlib's 104B and 267B make the call again after each wait slice (`mon_clock_hold_call_typed_or_restart`),
  so P is on the MON again when ESCAPE ends the program, and `mon_end_program_user_break` gives no
  address. ndmonlib has no field today through which it can tell nd100x "the break is after this call".

So the fix does not fit in ndmonlib alone. nd100x would have to take the address (or "after the call")
from ndmonlib at a user break: a new field on the shared call record, read by nd100x's halt path.

## MESCAPE's save, read 2026-12-26 (026-S3IMPIT)

The ESCAPE routine (commoncode 007170-007206) activates MESCA 033156 [V, TERMINAL-ESCAPE carve].

| Address | Word | What it does | Tag |
|---|---|---|---|
| 033156 | 174000 `BSET ZRO SSPTM` | alternative page table off | V |
| 033157-033160 | `LDA 140`, `STA I -27` | A := word 033317 = **002170 (ESCOP)**, stored in 033344 | V |
| 033161-033162 | `STZ I -27` twice | 033343 := 0, 033345 := 0 | V (the targets by P-relative arithmetic) |
| 033163-033164 | `BSET ONE SSPTM`, `JPL I 134` | alternative page table on; call through 033320 | V; the routine behind it not read [OPEN] |
| 033373 | 146173 `RADD CLD SX DB` | B := X (the datafield) | V |
| 033374 | 153612 `IRR 10 DP` | **A := level 1's P** | V |
| 033375 | 050074 `LDT 74` | T := word 033471 = **000025** | V |
| 033376 | 135074 `JPL I 74` | through 033472 = 004515 **XSTDF**: **word 25 := level 1's P** | V |
| 033377-033403 | `LDA -34` (033343); not 0 -> 033404; else `LDA -35` (033344 = ESCOP), `IRW 10 DP` | **level 1's P := ESCOP 002170** | V |
| 033404-033407 | `LDA 67`, `IRW 10 DP`, `LDA -42`, `IRW 10 DX` | the other case: level 1's P and X from 033473 and 033344 | V for the words; what 033343 not 0 means [OPEN] |

So MESCAPE, too, stores level 1's P into word 25 as it stands, with **no subtract**, and then sends level
1 to ESCOP. The 1 that comes off for 1B is therefore not on this path [V for the instructions read]. Which
of 033346-033372 decides that a program is in an INBT/OUTBT transfer (Figure 4.4's other branch) was not
traced [OPEN].

That leaves two readings, and the static carve cannot tell them apart:
- (a) level 1's P at the MON trap is the **word after the MON** (ND-100 hardware), and the print for 1B
  comes from a word-25 store made elsewhere with P - 1;
- (b) for the level-4 fast path, level 1's P is **on the MON** while INBT runs, and 032530-032533 is the
  error return (P + 1); the byte return is then P + 2 on a path not read.
Both are GUESS, NOT VALIDATED. INBT's two `IRR 10 DP` sites (032531, 032575) are read; which one is the
byte return, which the error return and which the wait is [I] from the order only.

## Next

1. Lane 2 decides it (MON lane low): probe MR1E (MON 1 at 5B) and probe TAH (MON 104 at 5B), each with a
   write watch on the terminal's input datafield word 25 from the call to the ESCAPE, and a stop at INBT
   032531 and 032575 on level 4. Read for each write: P, level, the value. Also level 1's P at INBT's
   entry 032471. That shows which P INBT sees (the MON or the word after it) and who writes the 5B.
2. Read the rest of HOLD (after 040663) for a `ZPREG` write.
3. Q123 (the field between ndmonlib and nd100x) does not depend on 1: either reading gives "the word after
   the MON" for 104B/267B, and the 1B answer stays as nd100x prints it today.
