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

## Next

1. Find and read the monitor routine MESCAPE (Figure 4.4), to see where the 1 comes off for an I/O wait.
2. Read the rest of HOLD (after 040663) for a `ZPREG` write.
3. Lane 2, if 1 stays open: a write watch on input datafield word 25 of the terminal during a 1B wait,
   then ESCAPE, and read who writes it last and with what.
