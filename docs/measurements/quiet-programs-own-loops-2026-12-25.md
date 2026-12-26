# Quiet programs that loop in their own code (2026-12-25)

Four programs from the documentation lane's quiet-program list make no MON call for a long time,
or repeat the same few calls. This page says what each one runs and why it goes round.

Marks on every line:

- **[measured]**: seen in a run.
- **[read]**: read in a file, a carve or the source.
- **[NOT VALIDATED]**: not checked.

All numbers are octal.

How the runs were made. nd100x's own shell (nd100x 0c2b5b5, ndmonlib 0464313), with the CPU trace
(`-t`) and `--mon-log`, on a private copy of the sintranx test root. sintranx has no CPU trace
switch yet (Q110), so the shell stands in for it. The shell shows the same MON calls as the
documentation lane's sintranx runs [measured].

## 1. TF-UTIL-N09, WP-RES-N09, WP-SPOL-N09 (user NOTIS)

The three files have the same first 120 words of code. Only the header words 0-10 differ [read].

The loop, in the order the trace shows it [measured]:

| Address | What happens |
|---|---|
| 000012 | MON 34B, then MON 33B at 000014 |
| 000045 | MON 27B GetRTDescr, buffer at 000026. sintranx writes U18 = 100016B, U20 = 0, U21 = 0 |
| 000050-000053 | `SAX 26; LDA 20,X` reads U20 (RSEGM, the program's reentrant segment) = 0, and stores it as SegmentNo in the 323B list at 000020 |
| 000056 | JPL I to 000266, which fills the list: (0, page 0, 26 pages, page 100, 0 pages) |
| 000303 | MON 323B SegmentOverlay, P+1. With SegmentNo 0 and RSEGM 0 it writes the swap copy and leaves memory as it was |
| 000304-000312 | the code ends in EXIT, back to L = 000057 |
| 000057 | `JMP I *-45` jumps through word 000002. That word is 0 in the file, so the program goes to 000000, then JMP 12, and starts again |

- The rate is 128 rounds in 30 s in the shell [measured]. The documentation lane gives about 600 a second on sintranx [NOT VALIDATED by me].
- What the code means [read]: the program puts its own reentrant segment over pages 0-25 (its own start-up code) and enters through word 2 of that segment. With no segment, word 2 is still its own 0, so it starts again.
- Owner [read]: the RSEGM that 27B gives back (0). It is not the CPU.
- Whether real SINTRAN gives these programs an RSEGM that is not 0 [NOT VALIDATED]. Boot 130 reads it.

## 2. WERRA-TEXT-PROC (user OTS-CRS-SOURC-1)

Header [read]: start 026242, restart 026242, bank 1 from 026231 to 120676.

The trace, in order [measured]:

| Address | What happens |
|---|---|
| 026243 | JPL I to 120141 |
| 120141 | JXZ, X = 0, goes to 120145 |
| 120145 | `ORA *0`, A = 074000 |
| 120146 | MON 34B |
| 120147 | `RADD CM1 CLD DX`, X = 177777 |
| 120150 | `LDA 3,X` reads word 000002, which is 0 |
| 120151 | `BSKP ONE 2 DA` does not skip, because bit 2 is 0 |
| 120152 | `JMP *0` jumps to itself, for ever. This is the ESCAPE address 120152 |

- In a 4 s trace, 929992 of 930000 instructions were this jump [measured].
- Word 000002 is in page 0, below the first word the program loads (026231), so the file puts nothing there [read].
- Owner [read]: the program, which decides on that word. It is not the CPU.
- What real SINTRAN gives at word 000002 of a page the program never loads [NOT VALIDATED].
  - The only lane-2 measurements of never-written pages cover pages 1-4: 011546B, 044602B, 172761B and 050055B. See `reentrant-subsystem-start-2026-12-09.md` section 7 [read]. Page 0 was not measured.
  - Boot 130 reads it.

## 2b. Real SINTRAN: lane-2 boot 123 (row DOCQ1)

Files read: `~/mlow-keep/b123-transcript.txt`, `b123-emulator.err` (the MON trace) and
`b123-md5.txt`. The md5 of WERRA-TEXT-PROC (fea745ab...) and of TF-UTIL-N09 (35f41f4c...) is the
same as the sintranx test root's copy [measured].

WERRA-TEXT-PROC, run by name as SYSTEM:

- Lane 2 prints `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION` and then @ [measured]. The error log then shows `ERROR * 15B:44B * ... * BAK01.120312B`, `SINTRAN III Runtime System`, `Privileged instruction` [measured].
- AT is P after the faulting instruction. So the instruction that faulted is at 120311 [read]. In the file, 120311 is `160003`, IOT 3, a privileged instruction [read].
- 120311 lies in the middle of words that are not code (120265-120330: stores through B, IOT, NLZ, IOX). It looks like data or text [read]. That it is data is a GUESS, NOT VALIDATED.
- The one MON call WERRA makes on lane 2 is MON 34B with P = 120147. sintranx makes the same call with the same P [measured]. The registers at that call differ [measured]:

  | | A | D | T | X | B | L |
  |---|---|---|---|---|---|---|
  | lane 2 | 074001 | 000004 | 0 | 0 | 110244 | 026244 |
  | sintranx (nd100x shell) | 074000 | 0 | 0 | 0 | 0 | 026244 |

  - A comes from `ORA *0` (OR with 074000), so lane 2's A had bit 0 set before 120145. D and B were already different at the start [read]. This is the same start-register difference as the M99 page (`m99-start-register-rows-2026-12-25.md`).
- sintranx never reaches 120311. In the 4 s trace, after MON 34B it only runs 120147-120152 and then the jump-to-self at 120152 [measured].
- So on lane 2 the test at 120151 (`BSKP ONE 2 DA` on word 000002) skips, the program goes on, and it ends in data at 120311 [read, from the code; the branch taken on lane 2 is NOT VALIDATED].
- Why the test skips on lane 2 [NOT VALIDATED]. `LDA 3,X` reads word 000002 with X = 177777, and A, D and B do not enter that read. So the cause should be the word itself, which is in a page the program never loads. That is a GUESS, NOT VALIDATED.
  - Boot 130 stops at 120151 and reads A (the word as loaded) to settle it.

An earlier lane-2 boot gives the sintranx answer for WERRA-TEXT-PROC:

- Boot 72 ran WERRA-TEXT-PROC as the first program after the start-up job ended. After 30 s, ESCAPE gave `USER BREAK AT 120152B` and then @ [measured, `~/mlow-keep/b72-transcript.txt` lines 47-52].
- 120152 is the jump-to-self that sintranx loops on. So run first, real SINTRAN does the same as sintranx: **SAME** [measured].
- In boot 123, WERRA-TEXT-PROC ran after other programs (VISI-SERVER-A05 and others) and gave the ERROR 24 [measured].
- Boot 188 (row MLB130) gives the same again [measured, `~/mlow-keep/b188-session.log` lines 61-63]. WERRA-TEXT-PROC was the first program after the start-up job; only the commands WHO-IS-ON and LIST-REENTRANT came before it. The row's ESCAPE gave `USER BREAK AT 120152B`.
  - A debugger was attached, but its stop at 120151B was never hit, so it did not stop the program [read, `b188-dbg.txt`]. That the stop was set outside WERRA's own address space is a GUESS, NOT VALIDATED.
- In the same boot, LIST-REENTRANT on base8 lists only the ND-500 standard domains CAT-CAT5-B and NC-A, and BACKUP-SYSTEM-I (segment 130B) [measured]. TF-UTIL-N09, WP-RES-N09 and WP-SPOL-N09 are not reentrant subsystems there, so @ starts them as `:PROG` files.
- So real SINTRAN's result depends on what ran before. GUESS, NOT VALIDATED: word 000002 is in a page the program never loads, so it holds what an earlier program left there. If so, sintranx's 0 is the answer of a fresh machine, and the difference only shows after other programs. Boot 130 reads the word.

TF-UTIL-N09, WP-RES-N09, WP-SPOL-N09, run by name as SYSTEM:

- Lane 2 prints nothing, and ESCAPE brings no @ back in the 25 s [measured].
- The lane-2 MON trace for TF-UTIL-N09 repeats the same four calls the shell shows, with the same return addresses and registers [measured]:

  | Call | Return address | Registers |
  |---|---|---|
  | MON 34B | 000013 | |
  | MON 33B | 000015 | A = 000240 |
  | MON 27B | 000046 | returns A = 0 |
  | MON 323B | 000304 | A 3, T 47, X 26 |

  B = 144200 on lane 2 and B = 0 in the shell. The code does not use B here [read].
- So real SINTRAN gives these programs RSEGM 0 too, and they loop on real SINTRAN as on sintranx: **SAME** [measured: the same call loop; U20 itself is read in boot 130].
- They also appear not to be in the reentrant table on base8, since a start by name ran the `:PROG` [measured: the `:PROG` code's calls are in the trace]. LIST-REENTRANT in boot 130 confirms it.
- On lane 2, ESCAPE gives no @. The transcript shows no `USER BREAK` line after any of the three ESCAPEs [measured].
- sintranx m17 gives the same: **SAME** [measured, 2026-12-25].
  - How it was run: `(NOTIS)TF-UTIL-N09` as SYSTEM on a fresh copy of the test root, left 25 s, then ESCAPE, then `WHO-IS-ON` after 10 s.
  - Nothing came back: no `USER BREAK`, no @, and `WHO-IS-ON` was not echoed.
  - The MON log has 53923 calls, still the 34B/33B/27B/323B loop up to the end of the run. No other call came after the ESCAPE.
  - Why ESCAPE does not stop the loop on either machine [NOT VALIDATED]. GUESS: the program switches to the alternative page table (33B) and sets the PTM bit every round, and SINTRAN may hold the break back while that state is on. Not read in the code.

## 2c. Run order changes real SINTRAN's answer [NOT VALIDATED]

The lane-2 runner's ESCAPE does reach a running program [measured]. In 23 kept transcripts (`~/mlow-keep/b*-transcript.txt`), the runner's ESCAPE row during a running program gives `USER BREAK AT ...` and then @. Examples:

| Boot | Program | Result |
|---|---|---|
| 66 | DB-GRAFS | `USER BREAK AT 145000B` |
| 72 | WERRA-TEXT-PROC | `USER BREAK AT 120152B` |
| 97 | FLOTE | `USER BREAK AT 101625B` |
| 64 | FMAC-1920C | `USER BREAK AT 20074B` |
| 65 | FILE-EXTRACT | `USER BREAK AT 143671B` |

The same programs give different answers on real SINTRAN, depending on when they run [measured]:

| Program | Run first after the start-up job | Run after other programs or probes |
|---|---|---|
| DB-GRAFS | boot 66: USER BREAK and @ | boots 90 and 91: no USER BREAK, no @ |
| WERRA-TEXT-PROC | boot 72: USER BREAK AT 120152B | boot 123: ERROR 24 AT 120312 |

**WERRA-TEXT-PROC status: same as real on a clean run; DIFFERENT after other programs.** Row `tools/image/lane2-commands/MLB290.cmds` (boot 288) repeats boot 123's order (only VISI-SERVER-A05 actually runs; the three other names are typed as LIST-FILES output files) and reads word 2 [measured, `~/mlow-keep/b288-dbg.txt` and `b288-transcript.txt`, read by me]:
  - At 120147B: A=074001B, X=0, PCR 004204B, word 000002B = 002526B (boot 280: 0). Three steps gave P=120153B, so bit 2 was 1 and WERRA did not take the jump-to-self loop.
  - At 120311B: A=140076B, X=1, B=14B, word 2 = 124007B.
  - The screen then gave `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION`, as in boot 123. So boot 123 is reproduced.
  - Which program left word 2 = 002526B is not read. That real SINTRAN leaves the previous program's (VISI-SERVER-A05's) word 2 in place for the next program, while sintranx starts with 0, is a GUESS, NOT VALIDATED. Word 2 also changed from 002526B to 124007B between the two stops, so WERRA writes it itself.
  - Seen in the files, cause not read: VISI-SERVER-A05's :PROG header word 0 (its start address) is 002526B, the same value WERRA found in word 2 [read, `od` of the sintranx test root copy]. WERRA's header is 026242 026242 026231 120676. Row `tools/image/lane2-commands/MLB300.cmds` reads word 2 (through the page table and at the physical address) while VISI-SERVER-A05 runs, at WERRA's :PROG start, and at WERRA's first instruction 026242B.
  - Boot 295 (MLB300) [measured, `~/mlow-keep/b295-dbg.txt`, read by me]: word 2 = 0 at 026242B and 120147B, P=120152B (the loop, as boot 280). Not a test of boot 288: the stops held the machine (026242B was hit in a loop by another level-1 program, PCR 004406B), so VISI-SERVER-A05 got almost no machine time before ESC. Rerun row `tools/image/lane2-commands/MLB300B.cmds` sets no stop until VISI has been stopped. That how long VISI runs decides word 2 is a GUESS, NOT VALIDATED.
  - Boot 299 (MLB300B, no stops while VISI ran) [measured, `~/mlow-keep/b299-dbg.txt`, read by me]: at WERRA's first instruction 026242B (PCR 004204B, A=1, X=075271B) words 0-3 are already 125002 125001 002526 146547, the same through D-space and I-space. They are unchanged at 120147B, and P=120153B after 3 steps: boot 288 reproduced. So word 2 = 002526B is in WERRA's memory before WERRA runs one instruction, and only when VISI-SERVER-A05 ran untouched first. sintranx gives WERRA word 2 = 0 (it takes the loop). Who writes the words, and whether it is the same physical page VISI used, is not read: the physical page was not found through the debugger.
  - Boot 311 (MLB300C) [measured, `~/mlow-keep/b311-dbg.txt`, read by me]: WERRA's logical page 0 is physical page 0x715 in both page tables (read with debug_variables 1201/1202; pages 1-63 run down to 0x6D6), and phys:0x1C5400 words 0-3 = 125002 125001 002526 146547. VISI's page was not read (three pauses, all in the idle loop), and the physical search was too big. Row `tools/image/lane2-commands/MLB300D.cmds` stops at VISI's first instruction and reads page 0x715 before VISI, at VISI's start, after VISI, and at WERRA's start.
  - Boot 321 (MLB300D) [measured, `~/mlow-keep/b321-dbg.txt`, read by me]: VISI-SERVER-A05 (PCR 004404B) and WERRA-TEXT-PROC (PCR 004204B) get the SAME physical pages: page 0 = 0x723 for both, and WERRA's whole normal page table equals VISI's (the pages are placed elsewhere in each boot; boot 311 had 0x715).
    | Moment | page 0 (phys 0x723) words 0-3 | page 14 (phys 0x715) words 0-3 |
    |---|---|---|
    | before VISI is typed | not read | 0 0 0 0 |
    | VISI's first instruction 002526B | 0 0 0 0 | 044140 054602 006006 146135 |
    | after VISI's ESC | not read | 044140 054602 006006 146135 |
    | WERRA's first instruction 026242B | 125002 125001 002526 146547 | 0 0 0 0 |
  - So page 0 held zeros when VISI started and VISI's run left the four words in it. WERRA was given the same physical page and found them [measured]. Page 14 changed back to 0 between VISI's end and WERRA's start, so WERRA's load wrote page 14 but not page 0. That the loader writes only the pages WERRA's :PROG image covers, and leaves the others as the last program left them, is a GUESS, NOT VALIDATED. That nothing other than VISI wrote page 0 is NOT VALIDATED either: page 0 was not read after VISI's ESC.
  - Boot 323 (MLB300E) [measured, `~/mlow-keep/b323-dbg.txt`, read by me]: the normal page table is the same at VISI's start and WERRA's start (logical page n -> physical 0x715-n, n = 0..63). Words 0-3 of every page, between VISI's ESC and WERRA's first instruction:
    | Logical pages | Words 0-3 |
    |---|---|
    | 0-11, 41-43 | unchanged (page 0: AA02 AA01 0556 CD67 hex = 125002 125001 002526 146547) |
    | 12, 23-32, 35-37, 40 | changed to other data (page 12 now holds the text ". [WTEXP", page 36 "E ARG. I") |
    | 13-22, 33, 34, 38, 39 | non-zero, then 0 |
    | 44-63 | 0 at both points |
  - This matches WERRA's :PROG header: the image covers 026231B-120676B. 026231B is offset 231B inside page 11, so words 0-3 of page 11 lie before it, and 120676B is in page 40. So the pages written by WERRA's load (12-40) are exactly the pages its image covers, and the pages outside it (0-11 below 026231B, 41-63) keep what VISI left [measured, by the page-by-page compare; the loader code that does it is not read]. Page 0 already held the four words right after VISI's ESC, so the boot-321 gap is closed.
  - sintranx starts each program with memory it does not share with the program before, so WERRA finds 0 and loops. The difference is real; what to do about it touches the one-CPU-per-program design and is a question for Ronny, not a proposed change.

INSTALL-TLX-B01 in boot 108 (run after others, with debugger stops) also gave no @ [measured].

- So on lane 2 a program's result seems to depend on what ran before it in the same boot. This is a GUESS, NOT VALIDATED. One guess at the cause: memory a program never loads still holds what an earlier program left there.
- Boot 194 tested DB-GRAFS directly, with no debugger: first after the start-up job, then again in the same boot [measured, `~/mlow-keep/b194-session.log` lines 130-140].
  - Run 1 gave `USER BREAK AT 14B` and @. Run 2 gave `USER BREAK AT 1232B` and @.
  - So DB-GRAFS loops and ESCAPE brings @ back on both runs. That is the same as sintranx (`USER BREAK AT 0B` and @): **SAME**.
  - The break address changes from run to run (boot 66 gave 145000B). That fits a loop that runs through the whole address space, so ESCAPE lands wherever P is at that moment [read, boot 90 trace]. The address is not a difference to fix.
  - So the no-@ answers in boots 90 and 91 came with the debugger attached. They are not SINTRAN's answer. That the attached debugger caused them is a GUESS, NOT VALIDATED: boot 91 had no stop set.
  - Boot 230, no debugger: WERRA-TEXT-PROC run twice in a row gave `USER BREAK AT 120152B` both times, so it is SAME on both runs [measured, MON lane low's report of `~/mlow-keep/b230-*`, not read by me]. Boot 230 ran row `tools/image/lane2-commands/MLB230.cmds` (the no-debugger twin of MLB130B: fresh base8, SYSTEM, MON trace on, WERRA md5 fea745ab as the first program after the start-up job, ESCAPE, WERRA again) [MON lane low's report; the row file not read by me]. MLB130B itself is queued again as boot 280.
  - Boot 280 (MLB130B rerun, debugger) [measured, `~/mlow-keep/b280-dbg.txt`, read by me]:
    - WERRA, both runs: the stop at 120147B (PCR 004204B) had A=074000B, X=0, and word 000002B through the normal page table = 000000. Three steps gave P=120152B, the jump-to-self loop, as on sintranx. So on a clean run word 2 is 0. Whether word 2 was non-zero in boot 123 is NOT VALIDATED.
    - 070416B, at both :PROG starts (A=145702B, PCR 045606B): the 8 words at 145702B are 144101 145753 "BPUN" 023400 "PROG" 023400, and the word at 144101B is 000000. The other 4 hits had A=000020B or 000010B with PCR 021606B, which are not :PROG starts.
    - TF-UTIL-N09 at 000046B (PCR 004404B): U20 (000052B, RSEGM) = 0 and U21 = 0.
  - So running WERRA a second time does not give the ERROR 24. Boot 123's ERROR 24 came after other programs (VISI-SERVER-A05 and others). That one of those changed word 2 is a GUESS, NOT VALIDATED.
  - For DB-GRAFS there is no run-order effect. The run-order question stays open only for WERRA-TEXT-PROC (boots 72 and 188 against 123). Boot 280 read word 2 = 0 on a clean run; a row that runs boot 123's programs first and then reads word 2 at 120147B is still to be queued.
- Until then, a row that compares with sintranx should run its program first after the start-up job, or say what ran before it.

## 3. How @ starts a name: RECOVER first looks in the reentrant table

From the L07 carve, S3CP segment `003-S3CP.asm`, and the note `ITEM6-PROGRAM-START-RECOVER.md` in
NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/`:

- A word at @ that is not a command runs RECOVER (070134) [read].
- RECOVER looks the name up in the reentrant-subsystem table (044002) FIRST. Only when it is not found does it go to the program-file path at 070374 [read].
- So a name NOTIS has set up as a reentrant subsystem starts that subsystem, and the `:PROG` file is not opened [read].
- Whether lane 2's base8 has these names in the table [NOT VALIDATED]. Boot 130 starts with LIST-REENTRANT.

## 4. The program-file path calls MON 167B

The program-file path at 070374, read in order [read]:

| Address | What happens |
|---|---|
| 070377 | MON 50, open the file |
| 070407-070413 | a test on the file's status word |
| 070414 | LDT, the file number |
| 070415 | `LDA 75`, A = the pool word at 070512 = 145702 |
| 070416 | MON 167B AttachSegment (REENT) |
| 070417 | JPL I to 021140 (LAMDI) |
| 070421 | MON 117, read from the file |

- 145702 is the label PAREE in SYMBOL-1-LIST, inside S3CP [read]. In the carved image (`003-S3CP.bin`, load base 30000) PAREE and the next word (PWSBC) are 000000 [read].
- S3CP has three MON 167B calls, at 046621, 067255 and 070416. All three take A from a pool word that holds 145702 [read].
- A scan of S3CP for instructions that reach PAREE by an address in the instruction (direct or indirect) found only these loads and one pool word at 070520. No such instruction stores into PAREE [read].
  - A store through X or B, or from another segment [NOT VALIDATED].
- 167B reads one parameter (GET1). Segment number 0 sets RSEGM to 0 and nothing else [read, from the ndmonlib 167B handler header, carved from REENT 067623]. I did not read GET1 myself.
- If PAREE is 0 when the program starts, GET1 reads the parameter at address 0 of S3CP's space. That word is not in the carved image, so the segment number the `:PROG` start gives 167B [NOT VALIDATED].
- Indirect evidence for RSEGM 0 on a `:PROG` start [read, other lanes' measurement]: the 27B handler header says PLANC-100-A-I01 and -B-I01 on lane 2 read U20 and gave 323B a SegmentNo of 0.

## 5. Not read

- **LAMDI (021140)** [NOT VALIDATED]. No carve gives its code. In the S3RTFIL carve that address is all zeros, and ten other segments have different code there. Which segment is mapped at 021140 while S3CP runs is not known, so whether LAMDI writes RSEGM is not known.
- **After MON 117** (070423-070465) [read / NOT VALIDATED]. No instruction stores into the RT description directly [read]. The routines it calls through pool words at 070515, 070520 and others are not read [NOT VALIDATED].

## 5b. Which lane fixes what

- **TF-UTIL-N09, WP-RES-N09, WP-SPOL-N09:** nothing to fix in the loop itself. Lane 2 makes the same calls [measured, boot 123].
  - ESCAPE in the loop gives no @ on either machine [measured], so there is nothing to hand over.
- **WERRA-TEXT-PROC:** the two machines differ.
  - If boot 130 shows that word 000002 is not 0 on lane 2, the fix is in how the program's unloaded pages are filled. That is the core lane (program memory set-up in nd100x and sintranx). Owner GUESS, NOT VALIDATED, until boot 130.
  - If instead the start registers matter, it belongs to M99 (start registers). That is NOT VALIDATED: the read at 120150 does not use them.

## 6. What boot 130 reads

Row `MLB130`, queued by MON lane low [read, its queue note]:

1. LIST-REENTRANT.
2. WERRA-TEXT-PROC. Stop at 120151: A, and word 000002 of the program's own space.
3. TF-UTIL-N09 by its bare name, then `(SYSTEM)TF-UTIL-N09:PROG`.
   - Stop at 000046 (after MON 27B): the 27B buffer at 000026, word 20 (RSEGM).
   - Stop at 070416 (the MON 167B on the `:PROG` path): A, T, the words A points at, and the page table (PCR).

Results go to `~/mlow-keep/b130-dbg.txt`. Not run yet [NOT VALIDATED].
