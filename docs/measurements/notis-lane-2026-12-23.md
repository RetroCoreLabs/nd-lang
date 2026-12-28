# NOTIS lane (lane 6), 2026-12-23

The NOTIS programs of user NOTIS, run one at a time on lane 2 and on sintranx with the same input, up to their
first difference.

**How it was run.**
- Lane 2: `tools/image/lane2-commands.sh` on a copy of `~/nd-planc-image/ND-PLANC.IMG`, with the program put on the
  work user and `ND100X_GUEST_MON_TRACE=1`. The trace shows the registers going in only.
- sintranx: a copy of the `~/m2-sxpin/sintranx` binary built 2026-12-23 10:29, on a private copy of
  `~/sintranx-test/root`, headless, `--mon-log 5`, MCP port 5941, run as `(NOTIS)NAME`.
- Both sides: `SET-TERMINAL-TYPE ,93` first. Then the program, then `53`, `HELP`, ESCAPE, unless the row says otherwise.
- The runs are in WSL `~/notis-lane/`: lane 2 in `l2/<run>`, the sintranx MON logs and screen in `logs-<run>`, and
  both screens in `<run>.res`.
- "SAME" means the visible text is the same line for line (ESC codes taken out), and the program's calls match in
  order where they were compared.

Programs the application lane already did are not repeated here: NOTIS-CALC, BG-UI0, NOTIS-ID-B06N, NOTIS-BG-SW-B02,
IR-SPADOK-SW-G03, IR-UPDATE-SW-G03, WP-MAIN-N09 and TF-LIB-COMPRESS.

| Program | Run | Result | Sent to |
|---|---|---|---|
| DS-SUBSTITUTE | n1 | SAME. The calls are 34B, 143B, 1B, then it waits for input. ESCAPE: `USER BREAK AT 24562B` on both. 143B's T output differs only by the terminal number (44B on sintranx, 1 on lane 2) | - |
| ID-SERVICE-B03 | n2, n2b, n2c | SAME once the set-up matches (n2c: run as NOTIS, with `(NOTIS)NOTIS-ID-B:INIT` and `(SYSTEM)UE-ERMSG-SW-C09:ERR` put on lane 2). Before that, the set-up was the first difference: n2 failed at 220B DirectOpen of `(NOTIS)NOTIS-ID-B:INIT`, because the lane-2 pack has no user NOTIS; n2b failed at 50B OpenFile of the short name `UE-ERMSG-SW-C:ERR`, which sintranx opens as UE-ERMSG-SW-C09 in SYSTEM (call #246) | set-up |
| ID-SETLNG-1-B03 | n3 | SAME (`Binary file (:D100):`, `:PROG file name`, then NO SUCH FILE NAME for HELP) | - |
| ID-TSSERVER-B03 | n4 | SAME: `NO ROUTINEERROR HANDLER, ERRETURN=000123B`. After the program has ended, the ESCAPE at the HELP command's `COMMAND:` prompt prints one more `@` on lane 2. That is not NOTIS and was not looked into | - |
| ID-USSERVER-B03 | n5 | SAME as ID-TSSERVER (the same extra `@` after the end) | - |
| BG-RAST-C04 | n6 | SAME: back at `@` at once | - |
| DS-SERVICE-D04 | n7 | Parts from lane 2 at MON 200B, a receive with T=040015B, call #25. sintranx answers at once (out A=020372B D=161610B T=000002B X=000142B); lane 2 waits while other programs make XMSG calls. Earlier in-words from 200B outputs also differ (#22 A 161610/161616, #24 X 1/11); lane 2's outputs are NOT VALIDATED. On screen, lane 2 prints `Missing mandatory parameter` and sintranx does not. The same place as BG-UI0 (round 52), behind the XMSG hold | coordinator (XMSG hold; MON lane high said XMSG 200B is not theirs) |
| DS-SUPPORT-D04 | n8 | SAME, including `EXIT  NOTIS-DS Support` at ESCAPE | - |
| IR-SERO-SW-G03, IR-EDIT-SW-G03, WP-SPOL-N09 | n9, n10, n14 | SAME: silent on both, the 34B/33B/27B/323B loop from P=13B, with the same in-registers. Already known (M129, the 323B loops; open) | - |
| DS-SEG1-D04, DS-SEG2-D04 | n15, n16 | The same loop with the same in-registers, silent on both. Only the ESCAPE break address differs: DS-SEG1 `USER BREAK AT 23B` on lane 2, `21B` on sintranx; DS-SEG2 `304B` on lane 2, `23B` on sintranx. This is "DS-SEG1 loop timing", under the plan page's [comparison rule](test-system-layout-2026-12-13.md) for the ESCAPE break address inside a computing loop. It is not ndmonlib BUGS M129, which is about loops of 323B calls and stays open. No monitor call is waiting when ESCAPE lands: every call of the loop answers P+1 at once (lane 2 makes about 8400 and 9200 rounds before the ESCAPE), so the break address is where P is in the program's own code. That is not the M194 rule (a waiting 1B / 104B); MON lane low agrees. On lane 2 the loops with the same P values gave 23B and 304B. DS-SEG1 was then run four more times on lane 2 (l2/n15a-d) with the same inputs: 23B every time (5 of 5). So lane 2's address does not spread out between runs. nd100x is an emulator that gives the same timing for the same script, so this says nothing about the spread on real hardware. The code, read from the :PROG file (file word 400B = address 0) with nd100-dis: 21B `STZ I ,X 61`, 22B `SKP IF DX GRE ST`, 23B `JPC -2` (back to 21B) is a three-word loop that clears 47B words (X from 0 to T=47B, set at 17B-20B), once per round between MON 33B (at 14B) and MON 27B (at 45B). So both breaks are inside this same loop: sintranx at the STZ, lane 2 at the JPC. Which instruction of the loop each CPU is at when it takes the break is the whole difference; it is not a MON question. A probe settles it: ELP3 (`~/notis-lane/probe/ELP3.MAC`, built with the real MAC and BRF-LINKER on lane 2: LOOP at 2B `AAA 1`, 3B `AAT 1`, 4B `JMP LOOP`, no monitor call), with ESCAPE after different waits. Lane 2 broke at 3B (10 s), 3B (5 s), 4B (7 s) and 2B (13 s); the same PELP3:PROG on sintranx, in a first run that kept no transcript, at 3B (2 s), 3B (5 s), 2B (7 s) and 4B (13 s); in a second run kept in `~/notis-lane/elp-sx/` (wait-02s.txt to wait-13s.txt, the four MON logs, md5.txt) at 4B, 4B, 4B and 3B. So sintranx stops at different words of the loop from run to run; 2B rests only on the run without a transcript. Lane 2 stops at all three words (its runs are in `~/notis-lane/elp`, `elp5`, `elp7`, `elp13`). sintranx checks the ESCAPE stop flag between 5000-instruction slices (nd100x `src/ndmon/nd100_run.c`) and prints P, the next instruction. So the break address of a computing loop is timing on both sides, not a fault. Sent to the core lane, which owns the run library | core lane (no change needed, as far as this shows); MON lane low told it need not act; no BUGS line (the coordinator) |
| IR-SERVICE-SW-G3 | n11 | SAME: the Swedish function menu and its answers | - |
| BG-PR0-EN-C04 | n12, l2/r21 | SAME once lane 2 has the segments (recipe 21 on a copy of `~/app-l2/wp1.img`, which has user NOTIS and its files: SEGFIL1 made as in lane B's segfil1b, then the DUMP-PROGRAM-REENTRANT / LOAD-REENTRANT-SEGMENT lines for NDR0B-NDR3B and PREN0C-PREN3C). Both print `"5;1h"7;1h/0d"1d/1;4a/1;4;4;4b`, then `"5;0h`, and go back to `@` | - |
| DS-BDSEG-D04:BPUN, DS-DDSEG-D04:BPUN | l2/bp, l2/bp4, logs-bp2 | SAME. `LOAD-BINARY name` as NOTIS on a copy of `~/app-l2/wp1.img`: both sides print `ERROR 24 AT  17505; PRIVILEGED INSTRUCTION` (BDSEG) and `ERROR 24 AT  72235; PRIVILEGED INSTRUCTION` (DDSEG), then `@`. Round 56 put DDSEG down as a SINTRAN error; it is the same ERROR 24 as lane 2 | - |
| DS-BSSEG-D04:BPUN, DS-DSSEG-D04:BPUN | l2/bp, l2/bp4, logs-bp2 | SAME. Both sides print nothing and compute until ESCAPE. Break addresses: lane 2 2176B and 101123B (BSSEG), 20535B and 20610B (DSSEG); sintranx 76421B (BSSEG), 20517B (DSSEG). They move between runs on lane 2 itself, so this is loop timing (the comparison rule) | - |
| HELP, then ESCAPE at its `COMMAND:` question | l2/bp, logs-bp | Differs (found while running the four BPUN rows). Lane 2: ESCAPE at HELP's `COMMAND:` question gives `@`. sintranx: no `@`; the next line typed (`LOAD-BINARY DS-BSSEG-D04`) is taken as HELP's answer and sintranx prints `HELP: not done: this name of an output file (the look-up answered 59)`. Not a MON call: the command processor. Why sintranx does it is NOT VALIDATED | core lane |
| NOTIS-RG1-EN-B (floppy 10193B00-EN-0, ND-10193 B00, catalogue md5 9b0d87dc...) | l2/nrg1, logs-nrg1 | SAME, and no round row had it. The floppy's files were put under user NOTIS on both sides; the product's installer (INST-RG-EN-100:PROG with its :COM file) was NOT run. Both sides print nothing and repeat MON 34B, 33B, 27B, 323B (SegmentOverlay), returning to 13B, 15B, 46B, 304B; lane 2 passes A=000003 D=000035 T=000047 X=000026 to 323B. The same silent 323B loop as the M129 rows. A run after the installer is still to do | - |
| INST-RG-EN-100 (the ND-10193 B00 installer, run as SYSTEM with XCOM:PROG and its :COM file under SYSTEM) | l2/nirg, logs-nirg | Differs at MON 70B (CallCommand), call #78 from P=003231. In, the same on both sides: A=000102 D=000141 T=000102 X=000142 B=000265 L=000362; the text is `COPY-FILE (SYSTEM)INST-RG-en-100:COM`, spaces, `(10193B00-en-0:FL-USER)`, with no apostrophe in its first 80 bytes. Lane 2 carries it out (`DIRECTORY NOT ENTERED`, then the next 70B with D=000030) and goes on to `Under which user do you want to place the :PROG files ?`. sintranx stops: `no apostrophe in the first 80 bytes of the text; not measured`. How SINTRAN finds the end of the text is NOT VALIDATED. Both sides first print `DIRECTORY NOT ENTERED` for the floppy copy, because the floppy is not mounted | MON lane low |
| INST-RG-EN-100, lane 2 only, answers `SYSTEM`, CR, `Y` (for when the 70B fix comes) | l2/nirg4, l2/nirg5 | Lane 2 goes on to `Installation of NOTIS-RG-ENG Version B`, the list of free segments and `Are enough segments available? (Y/N)`. After Y it copies `(10193B00-EN-0:FLOPPY-USER)NOTIS-RG1-EN-B:PROG` (`DIRECTORY NOT ENTERED`: this run had no floppy mounted), then asks `Insert floppy 10193B00-EN-1 in floppy station 1 unit 0`. The catalogue has no 10193B00-EN-1 (only 10193B00-EN-0 and two ND-10193 A disks), so this install cannot be finished on either side | - |
| INST-NC-ENG-B00:MODE (the ND-10530 B English installer, floppy ND-10530B, catalogue md5 66f9a14c...; `MODE INST-NC-ENG-B00:MODE,TERMINAL` as NOTIS, all the floppy's files already under NOTIS on both sides, floppy not mounted) | l2/nince, logs-nince | Differs at its first COPY-FILE, `@Copy-file "Ddbtables-D-C:vtm" (ND-:FLOPPY-USER)Ddbtables-D-C:vtm`. Lane 2: `"(ND-:FLOPPY-USER)DDBTABLES-D-C:VTM"` then `DIRECTORY NOT ENTERED`. sintranx: `COPY-FILE: not done: COPY-FILE with both names refused (which SINTRAN III names was not measured)`. The same for the NOTIS-CALC-E-B00:HELP copy. The CONVERT-A-TO-B copy, whose destination had just been deleted, is the same on both sides. That it depends on the destination already existing is a reading of this one run, NOT VALIDATED on its own. The lines before the first COPY-FILE are the same (`AMBIGUOUS FILE NAME` for `Delete-file Notis-Calc--B:help` on both) | core lane |
| CONVERT-A-TO-B (ND-10530 B, the installed files under NOTIS) | l2/nconv, l2/nconv2, logs-nconv, logs-nconv2 | SAME. Both ask `NOTIS-CALC-A (old) File Name :`; ESCAPE breaks at 34043B on both; a name that does not exist gives `Cannot open the old file (:CALC) !` and `@` on both. NOTIS-CALC-B00 on the same floppy is the application lane's | - |
| INST-RP-100-C02 (the ND-211065 C02 installer, floppy 211065C02-EN-01D, catalogue md5 4c149ba1...; run as SYSTEM with the floppy's files under SYSTEM; lane 2 on a copy of `~/app-l2/wp1.img` so that user NOTIS exists on both sides) | l2/nirp2, logs-nirp | Differs at MON 317B (ExecuteCommand), from P=076076. In, the same on both sides: A=000125 D=000001 T=000000 X=076067 B=000310 L=076206. sintranx stops at call #833, `DELETE-FILE (:)INST-RP-100-C:PROG`: `is not built here: an empty user name (not measured)`. Lane 2 carries it out with nothing printed and goes on. Lane 2 itself then fails at `RENAME-FILE (:)INST-RP-100-C:PROG !22D` (`ILLEGAL CHARACTER IN PARAMETER`, then FATAL ERROR and its clean-up), because the floppy directory 211065C is not mounted. A first lane-2 run on ND-PLANC.IMG (l2/nirp) stopped earlier, at `The user NOTIS does not exist`, so it was a set-up difference and is not used | MON lane high |
| INST-RP-100-C02 again, with its floppy mounted on both sides (lane 2: the image as FLOPPY.IMG in the run folder, which nd100x mounts on its own; sintranx: MCP `disc_mount` FLOPPY-DISC-1 unit 0 on a private copy; then `ENTER-DIRECTORY,,FLOPPY-DISC-1,0` on both; floppy md5 checked against the catalogue) | l2/nirp3, l2/nirp4, logs-nirp4 | The same first difference as the row above: sintranx stops at MON 317B `DELETE-FILE (:)INST-RP-100-C:PROG` with the same registers going in. With the floppy, lane 2 gets through `Initializing` to `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >` and, after CR, `Which language(s) should be installed`. The rest of the lane-2 install is still to do | MON lane high |
| INST-RG-100-C02 (the ND-210193 C02 installer, floppy 210193C02-EN-01D, catalogue md5 fb0926f2...; floppy mounted on both sides, lane 2 on a copy of `~/app-l2/wp1.img`) | l2/nirgc, logs-nirgc | The same first difference as INST-RP-100-C02: sintranx stops at MON 317B `DELETE-FILE (:)INST-RG-100-C:PROG`, from P=076076 with A=000125 D=000001 T=000000 X=076067 B=000310 L=076206. Lane 2 goes on to `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >` | MON lane high |
| DRAW0-B04 | n13, l2/r21, l2/r21t | Differs by set-up (question 59 on [the plan page](test-system-layout-2026-12-13.md), whether sintranx's TDV 2200 window has the graphics board fitted; until it is answered this is not a sintranx fault). The cause is the terminal, not a monitor call. With the segments loaded, lane 2 prints `SORRY! THIS IS NOT A TERMINAL WITH A GRAPHIC OPTION` and `Exit from NOTIS-DRAW`, on the console (terminal 1) and on terminal 39 (second terminal, after SET-AVAILABLE) alike. sintranx draws the NOTIS-DRAW menu. On terminal 39 the calls are the same through #78. #76 162B OutString sends the bytes `US ESC " 1 7 h` (words 017433B 021061B 033550B). #79 66B InBufferSpace answers skip with A=000076B on sintranx, and #80/#81 1B read 324B and 104B ("T", "D" with parity) that came back on sintranx's terminal. On lane 2 the call after 66B is 104B SuspendProgram, with no 1B in between; from that, lane 2's 66B found nothing waiting (its trace shows the registers going in only, so this is inferred). So sintranx's terminal answers the graphics query `ESC " 17 h` and lane 2's terminals do not. What a real TDV 2200 answers, with or without the graphic option, is NOT VALIDATED | coordinator (the terminal; core lane) |

**Open:**
- NOTIS-BG-SW-B02 must be run again for MON lane low's 50B fix (ndmonlib c5fb68e, committed 11:07). The
  `~/m2-sxpin` binary used here is from 10:29 and does not have it. The rerun waits for a new build there.
  The input is `APPBG`, an empty line, ESC, ESC, `LIST-FILES APPBG,TERMINAL`; the expected result is ILLEGAL
  CHARACTER IN PARAMETER (not yet run).
- NOTIS-DS-SW-D04 and the other programs that need the UE login are out of scope until the UE install runs on sintranx.

## What `(:)NAME` means on real SINTRAN (carve, L07)

Asked for the MON 317B difference in INST-RP-100-C02 and INST-RG-100-C02 (`DELETE-FILE (:)INST-RP-100-C:PROG`). Read in the NDInsight L07 carve, segment 006-S3FS, routine SEPOB at 056645B (`tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/056645-SEPOB/SEPOB.ASM`). Names are from the L07 symbol list (`re/segments-ref/003-S3CP/003-S3CP.symbols.txt`, lines 1703-1705).

- The delete worker DLFIL (120071B) calls the name resolver GFILI (057173B), and GFILI calls SEPOB at 057203B. This chain is read from the routine index, which was generated from the bytes.
- SEPOB reads the first character of the directory part (056711B) and of the user part (056744B-056747B) with GETCH. It compares each with 047, the apostrophe that ends a SINTRAN string (056730B, 056750B). A first character of 047 means the part is empty.
- With both parts empty, SEPOB takes the user index from M[146274B] = CUSER (056753B, through the pointer at 057125B), the directory index from M[146275B] = USDI (056761B, pointer 057126B), and the third value from M[146276B] = USNO (056763B, pointer 057127B). Then it goes to the common tail at 057067B, where 057103B-057111B return them.
- A named user is looked up by name instead (057016B GMUSI). `(DIR:)` goes to 056774B GMAIN. So only `(:)` takes these words.
- So `(:)NAME` is the user CUSER in its default directory USDI. It is not an error, and lane 2 does not stop on it.
- NOT VALIDATED: that CUSER is the user of the program making the call (only the symbol name says so); that the 317B path for DELETE-FILE reaches DLFIL; that SEPPA (042440B) hands an empty part to SEPOB as a string that starts with the apostrophe; and whether GFILI's fallback to (SYSTEM) is on for `(:)`. The setter of `,B40` is still open in `re/segments-ref/006-S3FS/CARVE-ANSWER-UNQUALIFIED-OPEN-USER-SYSTEM-FALLBACK.md`, section 7.
- Sent to MON lane high, which builds that case.

### The splitting before SEPOB, and the way from MON 317B to DLFIL

- SEPPA (042440B) splits `(X)Y` only. If the first character is not `(`, part 1 is written as just an apostrophe (042451B, 042524B). After `(` it copies up to `)` (042454B-042503B, `)` at 042474B) and ends part 1 with an apostrophe (042524B). The rest goes into part 2 up to the apostrophe (042553B-042603B). Error 21 is a bracket inside the name (042607B), and 44 a part that is too long (042612B). For `(:)INST-RP-100-C:PROG`, part 1 is `:` and part 2 is `INST-RP-100-C:PROG`.
- SEPST (042237B), called from SEPOB at 056700B, splits part 1 at `:`. It looks for `:` (042253B-042271B) and copies up to it into the first buffer (042273B-042317B). It ends that buffer with an apostrophe (042343B), copies the rest into the second buffer, and ends that one too (042356B-042424B). For `:`, both buffers are only an apostrophe, so SEPOB's tests at 056730B and 056750B both see 047. SEPOB reads the first buffer as the directory (B+27 at 056706B, then GDIRI) and the second as the user (B+37 at 056744B). With no `:` inside the brackets, the directory is empty and the whole text is the user.
- MON 317B to DLFIL: the dispatch ENT14 -> MFELL 072114B -> UECOM 050701B (003-S3CP) -> the shared command body is carved from the bytes in `re/mon-analysis/317B-ExecuteCommand/`. Read here from `segments/003-S3CP.bin` (load base 030000B; 050701B holds 146141 as that README says): command record 053303B = 055135, 177777, 120071, 0. The text at 055135B is `DELETE-FILE'`, and 120071B is DLFIL in the FILSYS symbol list (`segments-ref/006-S3FS/006-S3FS.symbols.txt`, line 495). DLFIL calls GFILI, and GFILI calls SEPOB.
- NOT VALIDATED: that SPUSH puts the caller's X, T and A in ,B0, ,B1 and ,B2 (both routines use them so); that the decoder reached from UECOM finds DELETE-FILE in this table and calls 120071B through FILSYS 016561B and CMMON 046135B (this comes from `command-processor/cmdtable-L07.generated.md` and the README); and what DLFIL does before GFILI.
- Sent to MON lane high. Lane B measures the same case on lane 2.

### MON 317B: what it reads and what it gives back (carve, L07 003-S3CP)

Asked for INSTALL-DS-D: COPY-FILE through 317B gets `DIRECTORY NOT ENTERED`, both sides return the same registers, lane 2's installer stops and sintranx's goes on. Read in NDInsight `re/003-S3CP.dis`, with names from `segments-ref/003-S3CP/003-S3CP.symbols.txt`.

- D is not read. UECOM's first instruction, 050701B `RADD CLD SL DD`, puts the return address L into D. 050703B `STF I` stores T, A and D into UECMR 145554B-145556B, and 050704B `STX I` stores X into UEXRE 145553B. So the caller's D (1 on lane 2, 52B in sintranx) is gone before anything reads it.
- At entry, A (the text address) goes to ,B-177 and T to ,B-200. T between 000422B and 001022B gives mode 4, otherwise mode 2 (050707B-050721B). Bit 6 of UEFLG 145462B is set (050722B-050724B).
- The text is upper-cased in a buffer at 144744B (050747B-050772B), after a call to resident 006572B (050746B), and its ending apostrophe is replaced there with CR (050773B-050776B). So the caller's own text is not changed, unlike the README's "upper-cased in place". What 006572B does is NOT VALIDATED.
- The return is the same for success and error. The command loop calls 050544B when UEFLG bit 6 is set (OPCOR 050273B and OPCOM 050316B; `command-processor/ITEM1-MAIN-COMMAND-LOOP.md`). That routine clears bit 6 (050564B), reloads X from UEXRE and T, A, D from UECMR (050566B-050567B), and jumps to the saved L (050570B). So the caller gets back its own T, A and X, whatever the command did.
- NOT VALIDATED: the error printing on the way back, whether a command error leaves a code that a later call reads, UEFLG bit 3 (050571B-050612B runs MON 70 when it is set), and what mode 2 and mode 4 mean. Why lane 2's installer stops then comes from something after 317B returns. The calls after it are the next thing to compare.

### Does a failed command leave an error code for a later call? (carve, L07)

- Command errors go out through MON 64 (ERMSG, 016714B) with the error number in A. SINCO does this, for example, at 051755B (`command-processor/ITEM3-ILLEGAL-COMMAND-AND-ERRORS-341-342.md`). Then the loop returns to the 317B caller through UECHE 050544B with the caller's own T, A and X.
- ERMSG saves its inputs into the GP4 register-save words (`mon-analysis/64B-WarningMessage/64B-WarningMessage.ASM`): the flag into 144253B GP4AL (016717B), T into 144231B GP4BR (016722B), the error code into 144234B GP4AR (016723B), and L into 144241B GP4EX (016725B). Every ERMSG overwrites them.
- Who reads GP4AR: every carved listing (`re/003-S3CP.dis`, `re/segments-ref/*/*.asm`, `resident/SINTRAN-DATA_commoncode.dis`) was searched for a word holding 144234. The hits are ERMSG's own pointer cell 017024B, and 115600B in 007-S3DMAC, which is in a table of three-word entries, one for each word 144221B-144235B in order. So no carved MON call reads it as a last error. MON 334B takes the error number as its input.
- NOT VALIDATED: ERMSG 016760B-016763B copies word 32 of the record at M[GP4BR] into word 21 of the RT description (RTREF 004007B), when the words at 004004B and 144253B are not zero (016754B-016757B). Whether a later call reads that word is the one open lead. Also not read: the routines ERMSG calls, whether `DIRECTORY NOT ENTERED` from COPY-FILE goes through MON 64 at all, and the segments that are not carved.
- Sent to MON lane high, and through the coordinator to the instruction lane.

### COPY-FILE's error print and MON 321B function 7 (carve, L07)

- COPY-FILE is COPFI 126312B in 006-S3FS (`file-system-s3fs/routines/126312-COPFI/COPFI.ASM`). Its error exits (126417B-126433B) put the code into frame word `,B 2` (126422B) and print through OUTRC 040730B and OUTST 041013B. They do not call MON 64. So `DIRECTORY NOT ENTERED` (error 26, `S3CP-PARSER/ERROR-TEXTS.md`) from COPY-FILE does not go through ERMSG, and the ERMSG RT-description copy does not apply to it. What frame word `,B 2` is, and who reads it after COPFI returns: NOT VALIDATED.
- MON 321B function 7 (the instruction lane's lead: INSTALL-DS-D, A=7 X=520B). The jump table at 065601B goes through 065610B `JMP I 30` to 066521B. That code loops 36B times (066521B-066535B): it reads `M[065413B + i]` (pool 066551B) and writes `M[145513B UESCR + i]` (pool 066550B). Then it calls 006512B CPYTU (pool 066546B), the routine that function 1 uses to copy words to the caller's X. So the words at 520B come from that copy, not from the RT description. Which words reach 520B-521B, and why lane 2 and sintranx then differ: NOT VALIDATED. Reading them needs the lane-2 breakpoint after 321B that the instruction lane proposed.

### MON 143B (RSIO) and the UECMD words (carve, L07)

- RSIO 051430B in 003-S3CP: B := 144200B (pool 051452B). If BCHFL 144075B is 0 (interactive), A := TTNO 144031B and T := A. Otherwise X := TTIFI 144032B, T := M[X+26], X := M[X+12], A := M[X+23]. At the end (051444B-051451B), D := that value, A := BCHFL, and the caller's B is put back. So an interactive program gets A = 0 and D = T = TTNO. Lane 2's D=T=1 for INSTALL-DS-D fits TTNO 1, the console; sintranx returns 52B. That TTNO is the terminal number comes from the symbol name only (NOT VALIDATED).
- 321B function 7 reads 30 words from 065413B. That address is the symbol UECMD, the area just before UEADM 065453B. What UECMD holds is NOT VALIDATED.
- Sent to MON lane low, MON lane high and the instruction lane.


- Lane B measured (:)NAME on lane 2 as LANE2, with probe `tools/image/nd100-probes/DCOL.MAC` (runs ~/laneB-keep/qdcol-t, qdcol-p). Results: `DELETE-FILE (:)DFA:DATA` deletes only LANE2/DFA:DATA, typed and through 317B. `(:)DFS:DATA`, a file only SYSTEM has, gives `NO SUCH FILE NAME` (A=000224 through 317B). This fits the SEPOB carve: the current user only, no fall-back to SYSTEM. Read from lane B's report; I have not rerun it.

### Reruns on sintranx b59df9f (md5 1813b13b..., core lane "rebuilt, safe")

- NOTIS-BG-SW-B02 (logs-nbgsw): APPBG gives `NO SUCH FILE NAME`; empty line; ESC, ESC; then `LIST-FILES APPBG,TERMINAL` gives `ILLEGAL CHARACTER IN PARAMETER` and the question `DIAGRAM FILE NAME :` again. This is the expected answer: SAME as lane 2.
- HELP, then ESCAPE at `COMMAND:` (logs-nhelp): sintranx now prints `@`, the same as lane 2. The next line, `LOAD-BINARY DS-BSSEG-D04`, runs as a command (`NO SUCH FILE NAME`, because the root has no such file). The HELP+ESC difference is gone.

### The ending CR of a command line (carve, L07)

- GCOM 035567B (003-S3CP) reads the command line one character at a time through TCI 027032B (segment 041-S3IMED). TCI calls MON 1 at 027063B. The loop at 035625B-035635B stores each character through CWRIT 027245B, and stops at CR (035632B-035634B). So the CR is taken out of the terminal input, and a program's first MON 1 waits for a new key. A line typed ahead after the CR is not read by GCOM (from the code shape only, NOT VALIDATED). Also NOT VALIDATED: TCI's LBYT path at 027043B-027057B, which reads from a buffer instead of MON 1.
- The instruction lane measured on lane 2: MON 321B with A=7 always gives the same 8 words at 520B (135303 170472 144151 050120 054602 032006 135106 135274). sintranx gives 0,0. From its report; not rerun by me.

### SSPTM in MON 321B function 7 (carve, L07)

- SSPTM is status bit 0, PTM. With PTM set, a read that is not P-relative goes through the alternate page table (ND-06.014.2A, ND-100 Reference Manual). Function 7 clears it before each read (066526B-066530B), so it reads M[UECMD 065413B + i] through the normal page table. UECMD runs up to UEADM 065453B, so it is 40B words long; function 7 copies 30 of them.
- Lane 2's 8 words (from the instruction lane) are not found in any carved L07 file (segments/*.bin, resident/*.bin, both byte orders). 003-S3CP.bin holds 023447 at 065413B. NOT VALIDATED: whether UECMD is filled while SINTRAN runs, or the page table maps something else there. A read of PCR and of the page at the lane-2 stop would settle it.

### MON 274B: what T holds (carve, L07)

- FOBJN 111411B-111431B (006-S3FS) builds the reply: B+1 = (low byte of B+114) shifted to the left byte + (high byte of B+120) in the right byte, so the directory index and the user index; B+3 = the object index; B+2 = the next-version object index. These come from the directory entry matched at 111350B-111376B (entry words 15, 16 and 6). So T is the index of the user who owns the file. The mapping of these words onto the T, A and D registers comes from the manual only (NOT VALIDATED).
- sintranx, INSTALL-ADA-A00 #1371 (`~/app-ue/logs-bas72-adaR`): `(PACK-ONE:ADA-COMMON)X...` gives T=41B. Lane 2 gives T=12B (from the coordinator). So the two sides number the user ADA-COMMON differently. The lane-2 call that answers A=1 is not found in `~/app-keep/adr/emulator.err`; I have asked the application lane for its line numbers.
- Found later (lane-2 run `~/app-l2/adaA/emulator.err`, lines 12866 and 22610, read by me): the two lane-2 calls are the same lookup of the same name, each followed by MON 54B DeleteFile. They answer A=0 and then A=1 (the object index; the file was made again in between), both with T=12B. So the only difference from sintranx is the user index in T.

### Who writes UECMD (carve, L07)

- The instruction lane measured on lane 2: after the failed COPY, 321B function 7 gives 000026B 000003B at 520B. Its earlier 8 words had been read through the wrong page table.
- UECMD 065413B runs up to MLINI 065450B (35B words). Its only writer found is MON 321B function 6 (066413B-066445B). That function copies 30 words from the caller, through UESCR 145513B, into UECMD with PTM switched, then calls MON 164 to write the segment back.
- The command processor also passes UECMD's address in A to MON 70 (047373B, 050604B) and MON 317 (067136B).
- No write to UECMD was found on COPY-FILE's error exit. The pool words holding 065413B are only 047425B, 050632B, 066451B, 066551B and 067224B. What word 1 (=3) is, and whether a good command clears it: NOT VALIDATED.
- MON 70 (COMSB 050673B) and MON 317 (UECOM 050701B) only read the buffer they get. They keep A in ,B-177 and copy the text from it at 050745B into the line buffer 144744B, upper-casing it up to the apostrophe. In 050540B-051400B there is no store back through that pointer. So UECMD is a command-text buffer to these calls. The deeper error exits are NOT VALIDATED.
- The instruction lane measured: INSTALL-DS-D never calls 321B A=6 (0 of 47 calls). UECMD words 0-1 are 0 before the 321B A=7 that follows the failed COPY, 26B 3 after it, and 0 after commands that worked. So SINTRAN fills UECMD from the failed command. In 003-S3CP.bin UECMD is `''` and zeros, a work area filled at run time. Its writer is not found in the carve. Next step: a lane-2 write watch on its physical words.
- MON lane high, probe UE7 on lane 2 (its report): DELETE-FILE of a missing file through 317B, then 321B function 7, gives 56B 3. With no 317B before it, 0 0. A second read gives 0 0, so reading empties it. ndmonlib 678a97b gives 26B 3 after the failed COPY-FILE. Lead for the emptying, NOT VALIDATED: after its copy, function 7 calls the routine at 030071B with A=066441B (066645B-066646B), and 066441B is the tail of function 6 that writes the segment back.

### INST-RP-100-C02 on lane 2 with the new wp1.img (md5 d4a3cce1..., private copy)

- Run l2/nirp7. Floppy md5 4c149ba1... checked. After `Initializing`, CR at `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >`, then `EN` at `Which language(s) should be installed`. The installer then prints `'NOTIS', illegal user name` over and over (22 times seen) and does not ask another question. On this pack user NOTIS exists (index 12B, 101 files) but is full: ndtool -u shows reserved 7338, used 7339, free -1. In emulator.err the MON 317B calls (from P=076077, A=000125, X=076067) repeat while it prints. Which command text gives `illegal user name`, and whether the full user is the cause: NOT VALIDATED. The trace does not show the text at X.

### Correction: MON 321B function 7 returns RERNU/RERPR, not UECMD (L07, with the instruction lane's lane-2 write watch)

- My earlier "function 7 = 066521B" was one jump-table arm off. Function 7 is 065747B. It reads from B-74 onward (B=144200B): 065755B `LDA ,B -74` = RERNU 144104B, and from 066035B the words from ,B -73 = RERPR 144105B. It copies them into UESCR 145513B, then out to the caller, then clears RERNU (066070B `STZ ,B -74`).
- The writer of RERNU, found by bytes in `segments/014-S3ERRP.bin` (load base 030000B): routine ERLIS 060033B. At 060041B `LDX ,B -146` (X := TTIFI), 060042B `STA ,X 30`, 060043B `STA ,B -74`, then MON 261 at 060067B. Names are from the 014-S3ERRP symbol list. Not read: who writes RERPR (the 3), and the meaning of the names (NOT VALIDATED).
- The UECMD sections above stand as a carve of functions 5 (066413B, which writes UECMD) and 6 (066521B, which reads it), not of function 7.
- INST-RG-100-C02 on lane 2 with the new wp1.img (run l2/nirgc2): CR at TERMINAL-STATUS. An empty answer to `Which language(s)` gives `One or more of the languages given are illegal.` and the question again. ESC then gives `the installation of RG is aborted`, CLEANUP, and `AMBIGUOUS SUBSYSTEM`. The next run answers EN.
- Why the RP-C02 installer loops (lane 2, runs l2/nirp10 and l2/nirp11, own DAP client on port 5943):
  - All 26 of its MON 317B commands run before the language question and come back normally. The command text is at 000125B, where A points.
  - The loop is in the installer's own XCOM script (text inside `INST-RP-100-C02:PROG`): `^MAIN_CHECK_PROG_USER: ^CALL CHECK_USER '<PROG_USER>' '0' '0'`. If the check fails, it types `'<PROG_USER>', illegal user name` and goes back to the label, with no question in between.
  - CHECK_USER sets RETURNVALUE 2 when `_PAGES_LEFT(USER) .LT. P1`. With P1=0 and user NOTIS at free -1, that holds, so it loops for ever.
  - So the cause is the full user NOTIS on wp1.img (reserved 7338, used 7339). It is not a SINTRAN difference.
  - The fix being tried, on my copy only: `ndtool --quotaadd NOTIS 2000`, then the same install again (run l2/nirp12).
- Run l2/nirp12 (my copy with `ndtool --quotaadd NOTIS 2000`: reserved 9338, used 7339, free 1999). After `EN`, the installer lists what it needs (SYSTEM: 10 files and 205 pages; NOTIS: 4 files and 157 pages; 2 segments and 149 pages), then `Checking resources`, `Copying the NOTIS-RP files` and `Loading the NOTIS-RP subsystem`. The script sent ESC 300 s into the loading, so the end is not seen. So the loop was the full user. Next: the same install on a copy of the application lane's new pack `~/app-l2/wp1q.img` (md5 5377632d...), with a longer wait (run l2/nirp13).
- Run l2/nirp13, on a copy of the application lane's `~/app-l2/wp1q.img` (md5 5377632d... checked; NOTIS reserved 9400, used 7339, free 2061; floppy md5 4c149ba1...). It goes through the resources list, `Checking resources`, `Copying the NOTIS-RP files` and `Loading the NOTIS-RP subsystem`. Then, in emulator.err:
  - the installer runs a command through MON 70 at P=103431B (A=210B) and ends with MON 0 at P=104321B;
  - the command processor prints `@`. It takes the blank line typed during the loading as a command, gives `AMBIGUOUS SUBSYSTEM` (MON 64 A=343B), and waits at `@` (MON 1 at P=027064B) for the rest of the 1200 s;
  - no `installation is complete` text is printed.
  - Whether the subsystem was really loaded, and what the MON 70 command was (probably the MODE file X-COM-001 seen in nirp11, which then fails a MON 123 with A=177777B): NOT VALIDATED.
  - Measured on the pack after the run (`l2/nirp13/back`): the installer wrote `RP-100-DUMP-C:LOG`, `RP-SETUP-C02:XCOM`, `NOTIS-RP0-EN-C02:PROG` and `NOTIS-RP1-EN-C02:PROG`. The log shows the load running as a mode job: `DELETE-REENTRANT NOTIS-RP-EN-C` (NO SUCH NAME), RT-LOADER CLEAR-SEGMENT and DELETE-SEGMENT-NAME RPEN0C/RPEN1C (SEGMENT NAME NOT DEFINED, the first time), `DUMP-PROGRAM-REENTRANT NOTIS-RP-EN-C (NOTIS)NOTIS-RP0-EN-C RPEN0C`, then `LOAD-REENTRANT-SEGMENT (NOTIS)NOTIS-RP1-EN-C RPEN1C`, where the log ends. So the lane-2 install loads the subsystem. The `AMBIGUOUS SUBSYSTEM` came from my own extra blank line.
- INST-RG-100-C02 on lane 2, on a copy of the application lane's wp1q.img (run l2/nirgc3, md5 5377632d... and floppy fb0926f2... checked):
  - after CR and `EN`, the resources list (SYSTEM: 10 files and 213 pages; NOTIS: 7 files and 351 pages), `Checking resources`, then `Copying the NOTIS-RG & NOTIS-RP files` (`approx. 3 minutes`);
  - nothing more for 1200 s;
  - the ESC at the end then gives an XCOM error: `First substring-expression equal to or less than zero!` at `^II == <_FIND(DISKFILE(II:),':')>`.
  - Whether the copy hangs or was only slow is NOT VALIDATED.
- nirp13's pack image was deleted by my script after the run (only the files taken off into `back/` are left). So the check of LIST-REENTRANT and the RPEN0C/RPEN1C segments runs as a new RP install that types those commands at the end (run l2/nirpchk).
- Note (the application lane, 2026-12-23): `~/app-l2/wp1q.img` (5377632d...) has no User Environment, so the runs nirp13 and nirgc3 above ran without UE. Whether that matters to them is NOT VALIDATED. From now on: `~/app-l2/wp1u.img`, md5 149ab2db..., which is wp1.img with `ndtool --quotaadd NOTIS 2062` (NOTIS: reserved 9400, free 2061; USER-ENVIRONMENT: 32 files). The RP check and the RG install are being redone on it.
- RP check run l2/nirpchk, on a copy of `~/app-l2/wp1u.img` (md5 149ab2db... checked; floppy 4c149ba1...): the lane-2 install completes. After `Loading the NOTIS-RP subsystem` it prints `The installation of NOTIS-RP is completed at 09:36:11` and says to put `@MODE (PACK-ONE:NOTIS)RP-100-DUMP-C:MODE,,` in HENT-MODE. Then `Hit CR, when you have read this. >`, `CLEANUP` and `E N D`. The planned check commands did not work:
  - `LIST-REENTRANT` was taken as the answer to `Hit CR`;
  - in the RT loader, `LIST-SEGMENT RPEN0C` gave `NO SUCH FILE NAME / PARAMETER NO. 1 IS ILLEGAL` (wrong parameters on my side).
  - So the list of loaded programs is not seen. The completion text is the evidence that the load finished.
- INST-RG-100-C02 on lane 2 on a copy of wp1u (run l2/nirgc4; pack and floppy md5 checked; insn-echo.py: all 6 typed lines came back whole):
  - after `Checking resources` it prints `W A R N I N G : You need at least 317 (octal) contiguous free pages on one of your segment files. The largest contiguous area is 277 pages.`, then `What do you want to do? (E-exit,C-continue,D-dump segfile)`;
  - my blank line, typed ahead, went in as the answer, and it printed a dump of SEGMENT FILE NO: 0 (all 177777 words).
  - So the base pack has too little contiguous room on its segment file for NOTIS-RG. This is a set-up fact of the pack, not a SINTRAN difference.
  - Next: the same run answering `C` (run l2/nirgc5).
- insn-echo.py on nirpchk, nirp13 and nirp12: one mismatch only, the `LIST-REENTRANT` in nirpchk, whose echo came after the install's own output (see above). No lost characters were found.
- Run l2/nirgc5, the same install answering `C`: after 1200 s nothing more. The ESC at the end shows the same `W A R N I N G : You need at least 317 (octal) contiguous free pages` again, so C does not carry on past the check. **Pack fix needed (not a sintranx item):** the test pack needs a segment file with at least 317B free pages in one piece for NOTIS-RG C02. wp1u has 277B at most.
- ND-210691 C02 floppy 2 is in the catalogue: `210691C02-EN-02D`, md5 24eaeaae..., at `images/24eaeaaecfd97c603c0e359b9d5f3d31/210691C02-EN-02D.img.gz` in the software archive. It holds the DS-DSSEG/DDSEG/BSSEG/BDSEG-C02:BPUN segments, DS-TRANS-EN-C02, DS-SERVICE-C02 and DS-BACKUP-EN-C02. Unpacked to ~/notis-lane/fl/ds-c02-2; md5 checked.
- How to give RG its 317B contiguous segment-file pages: the SINTRAN III Håndbok for driftsansvarlige (ND-30.003.7 NO, section 3.3.4 "Vedlikehold av segmentfiler", pages 107-108, in NDInsight `Reference-Manuals`) gives two plain SINTRAN procedures. A is `EXPAND-FILE SEGFILE:DATA`, then DELETE- and DEFINE-SEGMENT-FILE 0 in SINTRAN-SERVICE-PROGRAM. B is `CREATE-FILE SEGFIL1:DATA` (500 pages in its example), then `SINTRAN-SERVICE-PROGRAM`, `DEFINE-SEGMENT-FILE Y Y`, number 1, name SEGFIL1:DATA. After either, the manual says to repeat the cold start; in the RT loader, `SET-SEGMENT-FILE` picks the file to load into. Plan, after the DS products, on a copy of wp1u: procedure B in one lane-2 run that keeps the pack, then the RG install on that pack. Whether a lane-2 boot of the kept pack counts as the cold start the manual means: NOT VALIDATED, the run will show it.
- INSTALL-DS-C (ND-210691 C02) on lane 2, on a copy of wp1u with floppy 1 (run l2/ndsc1). It copies DS-XCOM:PROG and DS-INSTALL-C:XCOM, then prints the banner `Installation of NOTIS-DS for ND-100 Version C02` and `Language: English`. Then the questions:
  - `Will the database run on this machine? (Def: Yes)`;
  - `Do you want to install the NOTIS-DS Backup System on this machine? (Def: Yes)` (my `EN` answer here was refused, and the question came again);
  - `You may run DS together with WP version M or N. Will you use WP version M? (Def: Yes)`.
  - ESC aborts. Next run: defaults, then `N` (the pack has NOTIS-WP N), then defaults (run l2/ndsc2).
- Run l2/ndsc3, the same answers, then defaults. `User to hold the DATABASE files (Def: NOTIS-DS)`, then `Creating user NOTIS-DS ...`, `needs at least 70 free pages - now has 0`, and `How many pages do you want to give PACK-ONE:NOTIS-DS? (Def: 400)`. The default gives `NOT SO MUCH SPACE UNRESERVED IN DIRECTORY` at `@give-user-space PACK-ONE:NOTIS-DS 400`, then `INSTALLATION ABORTS ... There is not enough space in this directory.` On wp1u, ndtool says PACK-ONE has 38400 pages (11998 free), but the users' reservations add up to 42582 pages, so no page is unreserved. **Pack fix needed (not a sintranx item):** reservations must leave at least 400 pages (70 at the least) unreserved for NOTIS-DS.

## Prepared pack wp1v (for DS and RG), made with SINTRAN's own commands on lane 2

Base: wp1u (md5 149ab2db8a6bee9b62c7c2d0b75ad69a). Runs l2/prep1, l2/prep2, l2/prep3.

- prep1, `USER-STATISTICS ,,`, pages used out of reserved: SYSTEM 17539/24750, FLOPPY-USER 0/0, UTILITY 184/1002, BPUN-FILES 0/1000, SCRATCH 58/2500, RT 0/0, DOMAIN-USER 168/2000, RONNY 5/500, TEST 0/200, USER-ENVIRONMENT 1052/1230, NOTIS 7339/9400.
- **Pick: BPUN-FILES.** It has no pages used out of 1000, and no NOTIS product uses it. SCRATCH and DOMAIN-USER have more unused pages, but they hold files and other programs write into SCRATCH. SYSTEM, NOTIS and USER-ENVIRONMENT are needed.
- The command, Reference Manual ND-60.128.5 page 298: `@TAKE-USER-SPACE [<directory name>:]<user name>,<no. of pages>`. Rule 2: no more than the user's unused pages.
- prep2: `DIRECTORY-STATISTICS ,,` before showed `0 PAGES UNRESERVED AND 10543 PAGES UNUSED OUT OF 36945 PAGES`. Then `TAKE-USER-SPACE PACK-ONE:BPUN-FILES,1000` printed no error. After, it showed `1000 PAGES UNRESERVED AND 10543 PAGES UNUSED OUT OF 36945 PAGES`, and BPUN-FILES `0 PAGES USED OUT OF 0 PAGES`. (SINTRAN gives the disk as 36945 pages; ndtool -i says 38400.)
- prep3, Håndbok 3.3.4 way B: `CREATE-FILE SEGFIL1:DATA` / `NUMBER OF PAGES: 500`, then `SINTRAN-SERVICE-PROGRAM` / `DEFINE-SEGMENT-FILE Y Y` / `SEGMENT FILE NUMBER (OCT): 1` / `SEGMENT FILE NAME: SEGFIL1:DATA` / `EXIT`. No error was printed. ndtool -t shows `(SYSTEM)SEGFIL1:DATA;1 ... 500 pages`. The Håndbok says a cold start is needed after this. Whether a lane-2 boot counts as one is NOT VALIDATED; the RG run will show it.
- **wp1v = l2/prep3/ND5000.IMG, kept as ~/notis-lane/base/wp1v.img, md5 77a2d1a2df1318a81f9ab3a80f138cfd.**

## INSTALL-DS-C (ND-210691 C02) completes on lane 2 (run l2/ndsv9)

How each block was found and cleared:
- **ndtool copying used up the directory's unreserved pages.** wp1v booted as it is (l2/prep4): `1000 PAGES UNRESERVED AND 10042 PAGES UNUSED OUT OF 36945 PAGES`. The same pack after lane2-commands.sh copied the DS floppy files under SYSTEM with ndtool --put (LANE2_FILES, l2/nchk1): `0 PAGES UNRESERVED AND 9064 PAGES UNUSED`. Sent to the core lane for Question 63. Which field ndtool writes is NOT VALIDATED. From here on, lane-2 installs run with no LANE2_FILES, and the installer reads the entered floppy.
- **Starting the installer from the floppy.** `INSTALL-DS-C` gives `NO SUCH FILE NAME`, and `(FLOPPY-DISC-1:FLOPPY-USER)INSTALL-DS-C` gives `DIRECTORY NOT ENTERED`: FLOPPY-DISC-1 is the device, not the directory. `(FLOPPY-USER)INSTALL-DS-C` gives `NO SPACE IN DEFAULT DIRECTORIES` (PACK-ONE has its own FLOPPY-USER, 0 pages). What works is the floppy's volume name: `(210691C02-EN-01D:FLOPPY-USER)INSTALL-DS-C`.
- **"Is there already a version of NOTIS-DS on this computer? (Def: Yes)"** must be answered N. With the default it loops on `Where are the old files stored (Def: DOMAINS)` / `NO SUCH USER NAME IN MAIN DIRECTORY`.
- **Segment files.** `This system requires 1114 pages on the segment files.` On wp1v: `Give 392 more pages to a segment file, or create a new segment file ... containing at least 392 pages`. So a third segment file went in (l2/prep5, the same way-B steps): `CREATE-FILE SEGFIL2:DATA` 1000 pages, then `DEFINE-SEGMENT-FILE Y Y`, number 2, name `SEGFIL2:DATA`. Directory afterwards: `1000 PAGES UNRESERVED AND 9042 PAGES UNUSED`. **wp1w = wp1v + SEGFIL2, ~/notis-lane/base/wp1w.img, md5 5f3ed632670d6aa5477419dd3b0d8502.** On wp1w: `Segment files OK!`, with no cold start in between, so a lane-2 boot was enough here.
- **Floppy changes** (the application lane's method): at `Insert floppy 210691C02-EN-02D in drive 1, unit 0, and press RETURN.`, the keys `\377mount 0 <run folder>/FL2.IMG\n`, then CR. The same for 210691C02-EN-03D. Floppy 2 copied DS-DSSEG/DDSEG/BSSEG/BDSEG-C02:BPUN, DS-BACKUP-EN, DS-SERVICE and DS-TRANS-EN. Floppy 3 copied NOTIS-DSN-EN, DS-LISTN-EN, DS-UTILN-EN, NOTIS-DSN-EN:NDPF and DS-SUPPORT.

Answers in order: Enter (database here), Enter (backup system), N (WP version M), Enter (user NOTIS-DS), Enter (400 pages), Enter (user NOTIS), N (no old version), Enter, floppy 2, Enter, floppy 3, then Enter for the rest (accounting Yes, make ready Yes).
End of the run: `@MODE (NOTIS)DS-LOAD-EN-C02:MODE,(NOTIS)DS-LOAD-EN-C02:LIST`, `Wait ... defining *DSSYSTEM`, `The installation of NOTIS-DS for ND-500  version C02 completed.` Then the lines to add to XMSG-START:MODE (`DEFINE-REMOTE-NAME,,*DSSYSTEM,100`), HENT-MODE (`@MODE (NOTIS)DS-LOAD-EN-C02:MODE,,`) and LOAD-MODE (`@(NOTIS)DS-SERVICE` / `START-SERVER` / `SELECT-SERVER BS` / `START-SERVER`). (The start banner says "for ND-100", the end banner says "for ND-500".)
The pack after DS (normal LOGOUT) is kept as ~/notis-lane/base/wp1w-ds.img, md5 b5eeb338e2f78058c6b72b5260a5a67f, for IN-DS-ID-EN-A00 and RG.

## IN-DS-ID-EN-A00 (ND-211093 A00) completes on lane 2 (run l2/nida5)

On a copy of wp1w-ds. Started as `(211093A00-EN-01D:FLOPPY-USER)IN-DS-ID-EN-A00` with no ndtool copying before the boot. It is a menu installer (`INSTALLATION OF NOTIS-DS/ID for BUTTERFLY - 110`) with 5 modules, run in order 1 to 5.
- Module 1 (start information) shows messages answered with CR: `The DS/ID user interface files will be copied to sintran user NOTIS`.
- Module 2: `Do you want to delete the previous version of the product :` and `... the current version ...` have **no default**. CR gives `This is a YES/NO question!` and loops. Answered N and N: `No files deleted!`.
- Module 3: `The computer's SINTRAN version is ok.`, `Subsystem BACKUP-SYSTEM exist.`, enough free pages on SYSTEM and NOTIS, `There is enough continous pages free on SEGFILE.`, `There is enough free segments.`, `The environment is OK.`
- Module 4: UE-ERMSG-EN-C01:ERR, DDBTABLES-E06:VTM and UE-RENAME-A01:PROG are `not ... copied. Existing version is ok.` It copies NOTIS-DS-EN-C01:NDPF (to SYSTEM), NOTIS-DS-EN-C01, DS-BACKUP-EN-C01, DS-UTIL-EN-C01 and DS-LIST-EN-C01 (to NOTIS). Then `Remove floppy 211093A--01D` / `Insert floppy 211093A--02D`, done with the \377mount method, then CR. Floppy 2 copies NOTIS-ID-EN-B01 and ID-UTIL-EN-B01. Then `COPYING FINISHED`, and the mode files DS-LOAD-EN-C01:MODE and ID-LOAD-EN-B01:MODE run.
- Module 5: `INSTALLATION - FINISHED`. `Do you want to copy the parameterfile to floppy no. 1, and delete the file on user SYSTEM :` also has no default. Answered N. It ends with the HENT-MODE lines (`@MODE (NOTIS)DS-LOAD-EN-C01:MODE ...`, `@MODE (NOTIS)ID-LOAD-EN-B01:MODE ...`), the XMSG-START lines (`DEFINE-REMOTE-NAME,,*DSSYSTEM,<DSsystem>`, `...*IDSYSTEM,<IDsystem>`), `Remember to run the UE-RENAME program on user SYSTEM.` and `Ignore the message NO SUCH FILE NAME!`, then `NO SUCH FILE NAME`, then `@`.

Answers in order: 7 CR, N, N, 5 CR, floppy 2, 3 CR, N, then CR.
The pack after DS and DS/ID (normal LOGOUT) is kept as ~/notis-lane/base/wp1w-dsid.img, md5 a9b749a9d90040a9de9edceedabfc810. RG-C02 runs next on a copy of it.

## RG-C02 (ND-210193 C02) completes on lane 2 (run l2/nrg1)

On a copy of wp1w-dsid, started as `(210193C02-EN-01D:FLOPPY-USER)INST-RG-100-C02` with no ndtool copying first. Answers: CR (continue), EN, C, then CR. It reports `User SYSTEM with room for 10 new files and 213 free pages` and `User NOTIS with room for 7 new files and 351 free pages`, then checks resources, copies the files, and loads the subsystems. The segment-file stop seen on wp1u (317B contiguous pages needed, 277B there) does not come back on wp1w. Ends: `The installation of NOTIS-RG & NOTIS-RP is completed at 09:37:45`, then `Include the following command in HENT-MODE: @MODE (PACK-ONE:NOTIS)RG-100-DUMP-C:MODE,,`, `A new revision of the DDBTABLES file is copied ... extension NEW`, `CLEANUP`, `E N D`, `@`.
The pack with DS, DS/ID, RG and RP (normal LOGOUT) is kept as ~/notis-lane/base/wp1w-dsid-rg.img, md5 438d034f474a62de81c245de9ff4f552.

## sintranx half: INSTALL-DS-C, first difference (run ~/notis-lane/sx/sds1)

sintranx ~/m3-sxpin (md5 d6d33a930f7f55192a1ca661926a15d0), on a private copy of ~/sintranx-test/root. It is driven through the MCP server (notis-drive.py: console log-in as SYSTEM, each answer after the screen has been quiet 8 s, floppy changes by disc_unmount/disc_mount). The test root already has a user NOTIS-DS; the lane-2 pack had none.
Same input as lane 2 run l2/ndsv9: `SET-TERMINAL-TYPE ,93`, floppy 210691C02-EN-01D in FLOPPY-DISC-1 unit 0, `ENTER-DIRECTORY,,FLOPPY-DISC-1,0`, `(210691C02-EN-01D:FLOPPY-USER)INSTALL-DS-C`.
- Both sides print `Copying File DS-XCOM:PROG ...` and `Copying File DS-INSTALL-C:XCOM ...`.
- Lane 2 then prints `Installation of NOTIS-DS for ND-100 Version C02`. sintranx prints `Undefined variable referenced` / `<EN>^CALL ABORT_INSTALL '"(<DSPRODNO>:FLOPPY-USER)<DSINSTALL>')"','<LVSTR(2:)>'` / `INSTALLATION ABORTS` / `"(:FLOPPY-USER)DS-INSTALL:XCOM`.
- In the script (DS-INSTALL-C:XCOM, GET_INFO): `^LVSTR:='<_FULLFILENAME('(<DSPRODNO_100>:FLOPPY-USER)<DSINSTALL>')>'`, then `^DS100==LVSTR(1:1).NEQS.'!'`, then the same for `DSPRODNO_500`, then `^IF DS100 THEN ^DSPRODNO:==DSPRODNO_100`. When both names fail, DSPRODNO is never set.
- **The MON call.** MON 256B FullFileName, called by DS-XCOM-A05 from 074373B. Name `(210691:FLOPPY-USER)DS-INSTALL`, default type `XCOM`.
  - lane 2 (emulator.err line 11721): `[GMON 256B] P=074373 A=001411 D=000061 T=001272 X=001275 B=001442` -> `[GRET 256B] skip A=001411 D=000061 T=001272 X=001275`
  - sintranx (MON log DS-XCOM-A05-20261224-124635-T1-2.LOG, #98): in `A=001411B D=000061B T=001272B X=001275B L=074722B B=001442B` -> `return P+1, error 26B`, out A=000026B.
  - The next call, `(210794:FLOPPY-USER)DS-INSTALL` (the ND-500 product number), returns P+1 with A=000026 on BOTH sides, as the script expects.
- So on lane 2 the directory `210691`, short for `210691C02-EN-01D`, and/or the file `DS-INSTALL`, short for `DS-INSTALL-C`, are found. On sintranx they are not. Which of the two shortenings sintranx misses is NOT VALIDATED, and so is the exact text lane 2 writes back as the full name.
- Sent to the MON lane high. The sintranx DS half stops here until it is fixed.

## sintranx half: RG-C02, first difference (run ~/notis-lane/sx/srg1)

The same set-up as sds1. Input as lane 2 run l2/nrg1: floppy 210193C02-EN-01D, `ENTER-DIRECTORY,,FLOPPY-DISC-1,0`, `(210193C02-EN-01D:FLOPPY-USER)INST-RG-100-C02`.
- Both sides print the banner `Installation of NOTIS-RG & NOTIS-RP version C on ND-100` and `Initializing WAIT approx. 60 seconds.......`.
- Lane 2 goes on to `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >`. sintranx stops:
  `[STOP] ExecuteCommand (317B) from an ND-100 program: the command CREATE-FILE (line CREATE-FILE (:)INST-RG-100-C:PROG 0) is not built here: CREATE-FILE (user) of a user that is not there (not measured)`, `at P=076076: A=000125 D=000001 T=000000 X=076067 B=000310 L=076206`.
- lane 2, the same call (l2/nrg1/emulator.err line 12118, the first 317B): `[GMON 317B] P=076077 A=000125 D=000001 T=000000 X=076067 B=000310 L=076206` -> `[GRET 317B] P+1 A=000125 D=000001 T=000000 X=076067`. (The lane-2 trace prints P one higher than sintranx; that both name the same MON instruction is NOT VALIDATED.) The command text on lane 2 is not in its trace; that it is the same line is NOT VALIDATED, though the registers and buffer address match.
- `(:)NAME` is the current user's file (lane B's finding above). sintranx takes the empty name before `:)` as a user that does not exist.
- Sent to the core lane (command processor). The sintranx RG half stops here until it is fixed.

## sintranx half: IN-DS-ID-EN-A00, first difference (run ~/notis-lane/sx/sid1)

The same set-up as sds1. Input as lane 2 run l2/nida5: floppy 211093A00-EN-01D, `ENTER-DIRECTORY,,FLOPPY-DISC-1,0`, `(211093A00-EN-01D:FLOPPY-USER)IN-DS-ID-EN-A00`.
- Lane 2 prints the `INSTALLATION OF NOTIS-DS/ID for BUTTERFLY - 110` MESSAGE screen. sintranx prints `SINTRAN file-error when calling file!` / `^callfile (211093:f)in-:init` / `NO SPACE IN DEFAULT DIRECTORIES`, and the program ends by itself (MON 0B).
- The name is shortened three ways: directory `211093` (for 211093A00-EN-01D), user `f` (for FLOPPY-USER), file `in-` (for IN-DS-ID-EN-A00), with type `init`.
- **MON 256B FullFileName**, from 074373B:
  - lane 2 (l2/nida5/emulator.err line 11191): `[GMON 256B] P=074373 A=000527 D=000021 T=000410 X=000413 B=000560` -> `[GRET 256B] skip A=000527 D=000021 T=000410 X=000413`
  - sintranx (MON log IN-DS-ID-EN-A00-20261224-125458-T1-1.LOG, #78): in `A=000527B D=000021B T=000410B X=000413B B=000560B` -> `return P+1, error 26B`
- **MON 50B OpenFile**, from 103325B, on `(211093:F)IN-` with type INIT:
  - lane 2: `[GMON 50B] P=103325 A=000524 D=000004 T=000003 X=000527 B=000677` -> `[GRET 50B] skip A=000102`
  - sintranx (#80): in `A=000524B D=000004B T=000003B X=000527B B=000677B` -> `return P+1, error 73B`, which is the `NO SPACE IN DEFAULT DIRECTORIES` printed.
- This is the same kind of failure as the DS stop (MON 256B on `(210691:FLOPPY-USER)DS-INSTALL`): lane 2 finds shortened directory, user and file names; sintranx does not. That it is one cause is NOT VALIDATED.
- Sent: MON 256B to the MON lane high, MON 50B to the MON lane low.

## Set-up difference: the sintranx test root already has user NOTIS-DS

~/sintranx-test/root holds a folder NOTIS-DS (a user) before any install. The lane-2 packs (wp1u, wp1v, wp1w) had no NOTIS-DS until INSTALL-DS-C made it (`Creating user NOTIS-DS ...`). So on sintranx the installer's `checking user NOTIS-DS` step meets an existing user, where lane 2 created one. No sintranx run has got that far yet (sds1 stops earlier, at MON 256B).

## Lane 2: MON 256B and 50B on shortened directory, user and file names (probe MONFN, run l2/prbfn1)

Probe `tools/image/nd100-probes/MONFN.MAC` is MONFG's code with a new table. It is not committed: only this page is committed from this lane. As SYSTEM, with floppy 210691C02-EN-01D in FLOPPY-DISC-1 unit 0 and 211093A00-EN-01D in unit 1 (private copies with one extra file each), both entered. For 256B, A is the 40-word buffer filled with 177777 first, D=22. On success, A D T X come back unchanged.

| | name (type) | 256B | written back |
|---|---|---|---|
| a | `(210691:FLOPPY-USER)DS-INSTALL` (XCOM) | skip | `(210691C02-EN-01D:FLOPPY-USER)DS-INSTALL-C:XCOM;1'` |
| b | `(210691C02-EN-01D:FLOPPY-USER)DS-INSTALL-C:XCOM` (XCOM) | skip | the same |
| c | `(210691:F)DS-INSTALL` (XCOM) | skip | the same |
| d | `(210691:FLOPPY-USER)NOSUCH` (XCOM) | P+1, A=56B | buffer untouched |
| e | `(210691:NOUSER)DS-INSTALL` (XCOM) | P+1, A=46B | untouched |
| f | `(PACK:SYSTEM)SINTRAN:DATA` (DATA) | skip | `(PACK-ONE:SYSTEM)SINTRAN:DATA;1'` |
| g | `(211093:f)in-` (init) | skip | `(211093A00-EN-01D:FLOPPY-USER)IN-DS-ID-EN-A00:INIT;1'` (type in capitals; the last word 023777 keeps the fill's 377 byte) |
| h | `(21:FLOPPY-USER)UE-RENAME-A01:PROG` (21 fits both floppies) | P+1, A=27B | untouched |
| i | `(999:FLOPPY-USER)DS-INSTALL` (no such directory) | P+1, A=26B | untouched |
| j | `(210691:FLOPPY-USER)DS-` (PROG; several files fit) | P+1, A=57B | untouched |

50B OpenFile (A type, D=4, T=3, X name; each followed by a 43B close-all, which skips): a's name skip, A=101B; c's skip, A=101B; g's skip, A=101B; h's P+1, A=27B; i's P+1, A=26B.
Control run l2/prbfnb, the same program with no floppy entered: every floppy name gives P+1, A=26B; f as above.
The whole octal buffers went to the MON lane high (256B) and the MON lane low (50B).
Separately (DS-XCOM probe, run l2/prb1): `^callfile (999:FLOPPY-USER)NPRB-ONE:XCOM` prints `DIRECTORY NOT ENTERED`.

## Lane 2: starting NOTIS-WP on the pack with DS, ID and RG installed (2026-12-24, run l2/nwp1)

- Pack: copy of `wp1w-dsid-rg.img` (md5 438d034f474a62de81c245de9ff4f552). Disk after the run: 517525a4b0f7a88c94e0c4a732e7face.
- As SYSTEM: `@MODE (NOTIS)WP-100-DUMP-N:MODE,,,,,` returned to `@`. Its own text says it dumps NOTIS-WP from `(NOTIS)WP-MAIN-N0` and NOTIS-TF from `(NOTIS)TF-MAIN-N`. LIST-REENTRANT then showed `NOTIS-WP` on segment 152B and `NOTIS-TF` on 153B, beside WP-PRINT 143B, NOTIS-DS 160B, DS-BACKUP-EN-C02 163B, NOTIS-RG-EN-C 164B, NOTIS-RP-EN-C 166B and the UE-* programs.
- Logged in as NOTIS (blank password), `SET-TERMINAL-TYPE ,93`, then `NOTIS-WP`. The answer was:
  `You must log in via USER-ENVIRONMENT`, and then `@`.
- So on lane 2, NOTIS-WP does not run from a plain login. It needs a USER-ENVIRONMENT login first. That set-up (UE-LOAD:MODE, and adding the user to USER-ENVIRONMENT) is NOT VALIDATED and has not been done yet. That is the next step for a reference run.

## Lane 2: NOTIS-WP runs after a User Environment login (2026-12-24, runs l2/nwp2 to l2/nwp8)

Every run starts from a copy of `wp1w-dsid-rg.img` (md5 438d034f474a62de81c245de9ff4f552), as SYSTEM on the console. The steps that work (run nwp8, disk afterwards efe50d2dc6672a6c479a34dfa5314a73):

1. `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,`
2. `UE-FUNC-C START-PROFILE-MANAGER` prints `UE P.server is started`. `RT UEXPS` alone (nwp2) left the server passive, and UE-PMAN-C then said "Profile server not available".
3. `UE-AUTOMATIC-LOGIN N,1,1` turns UE on for the console, then `LOGOUT` and ESC. The UE login form asks for user name, password and project password.
4. User SYSTEM, password UEPASS, empty project password. The UE installer says the first UE login is SYSTEM with any password, and that password then becomes SYSTEM's (application lane run `~/app-l2/uer1`). A blank password is refused with "Lösenord måste anges", a password must be given (nwp4).
5. The main menu (HUVUDMENY) comes up. Its word-processing entry, "Skapa ett nytt dokument", asks for the program `NOTIS-WP-SW` and says it is not installed. The pack has the English NOTIS-WP (nwp6, nwp7).
6. Menu 7 "Gå till SINTRAN" gives `@` inside the UE session. There `NOTIS-WP` starts. It shows "Initializing", the menu bar (Fetch Update Store Append List Inspect Delete) and `NOTIS-WP - EDITOR -Version N09-100  1988-12-28`. NTEST typed into the menu line opened Store and gave "0 lines stored".

The full transcript and the MON trace are in WSL `~/notis-lane/l2/nwp8/`: 10083 `[GMON nnnB]` lines in `emulator.err`. This is the reference that sintranx must match. Kept pack step: `~/notis-lane/base/wp1w-ue1.img` (b4f8d613dedcfacd4201ffde03a18d03), the disk after steps 1 to 4 (run nwp5).

**UE language is not the same on both sides.** The lane-2 pack has the Swedish UE C03, from 210518C03-SW-01D (UE-LOGIN-C03:PROG md5 7373ebbb0e04c261d711eb6a8cc49e37). The sintranx test root has an English UE C03 (`USER-ENVIRONMENT/UE-LOGIN-C03.PROG` md5 94fd9c01966931785c31c4d70b6d43bf, "Enter password for user SYSTEM"). The floppy catalogue has English UE texts only for C02 (210518C02-EN-01D) and C01, and Swedish only for C03. So the two sides are compared only where text language does not matter: MON calls, files and flow.

**Open point:** where the test root's English UE C03 came from is not known.

## sintranx: NOTIS-WP from a plain SYSTEM login (2026-12-24, run sx/swp1)

- Binary `~/m2-sxpin/sintranx` (sintranx fd2d585), md5 3326235d1b38c0024b39ee21015f235d. Private copy of the test root, XMSG link removed, port 5941.
- The test root has NOTIS-WP's files: `NOTIS/WP-MAIN-N09.PROG`, WP-CMD, WP-EDITOR, WP-IO, WP-PRINT, WP-RES, WP-SPOL, TF-MAIN-N09 and WP-100-DUMP-N.MODE.
- As SYSTEM, `SET-TERMINAL-TYPE ,93`, then `NOTIS-WP` and then `(NOTIS)WP-MAIN-N09`. Both gave `You must log in via USER-ENVIRONMENT`, then `@`. That is the same as lane 2 (run l2/nwp1, there logged in as NOTIS).
- The MON log `NOTIS-WP-20261224-142531-T1-1.LOG` has 292 calls, ending with 72B, then 0B "ended by itself". By number: 165 × 323B, 67 × 117B, 38 × 2B, 4 × 322B, 3 × 321B, and one each of 0B, 11B, 12B, 27B, 33B, 34B, 50B, 72B, 76B, 114B, 143B, 257B and 312B (33B and 34B twice). The three 321B UEAdministrator calls are A=1 (the 24-word buffer written as 0, skip) twice and A=2 (skip).
- **Call by call against lane 2 (nwp1, 7407 `[GMON nnnB]` lines):** the calls from the first 321B (P=125205, A=1, X=047332) on come in the same order: 321B, 143B, 257B, 50B, 76B, then 117B reads. Lane 2 also makes its own 131B calls in between; sintranx does not log those. The registers out match except one:
  - **First difference: MON 143B ExecutionInfo** (sintranx call #11, return to 125224B). In: A=000000 D=000001 T=000003 X=000001 on both sides. Out on lane 2: A=000000 D=000001 T=000001 **X=000012**, P+1. Out on sintranx: A=000000B D=000001B T=000001B **X=000000B**, P+1.
  - 257B gives error 255B and 50B skips with A=101B on both sides. 76B skips with A=200B on both sides.
  - (An earlier count here said nwp1 had no MON trace lines. That came from a pattern that matched only the bare `[GMON]` form. It was wrong.)

## sintranx: NOTIS-WP as NOTIS, and the UE set-up steps (2026-12-24, runs sx/swp2, sx/swp3)

Binary `~/m2-sxpin/sintranx` md5 3326235d1b38c0024b39ee21015f235d (fd2d585), private copy of the test root each time.

- **swp2, logged in as NOTIS:** `NOTIS-WP` gives `You must log in via USER-ENVIRONMENT`, as on lane 2. MON 143B (call #11) now returns X=000017B. The test root's USERS.JSON has NOTIS at index 17B and SYSTEM at 0. On the lane-2 pack, NOTIS is user [012], and lane 2 returned X=000012. So 143B's X with T=3 is the logged-in user's index on both sides. The earlier difference came from the user, and **there is no gap here**.
- **swp3, nwp8's UE steps as SYSTEM:**
  1. `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,` gives `NO SUCH FILE NAME`. **This is the first difference, and it is a set-up difference.** The test root's `USER-ENVIRONMENT` folder has no MODE and no DATA files: no UE-LOAD:MODE, no UE-ENABLE:MODE, no UE-USER-PROFILE:DATA and no UE-TERM-PROFILE:DATA. The lane-2 pack has all of them after the UE install. The test root holds the UE programs only.
  2. `UE-FUNC-C START-PROFILE-MANAGER` gives `"UE-FUNC-C" NO SUCH FILE NAME`. That follows from step 1: UE-LOAD is what dumps UE-FUNC-C reentrant.
  3. `UE-AUTOMATIC-LOGIN N,1,1` gives `UE-AUTOMATIC-LOGIN: not in sintranx yet`. This is a command-processor gap (core lane).
  4. After `LOGOUT` and ESC, SINTRAN's own `ENTER` prompt came up, not the UE form. That is expected, since UE was neither on nor loaded.
- The MODE job here was typed at `@`. It ended on the missing file, so this run says nothing yet about MODE jobs as such.

## sintranx: UE-LOAD:MODE with the lane-2 UE files (2026-12-24, run sx/swp4, lane 2 run l2/nwp9)

**This is a measuring set-up, not the test root.** The UE MODE and DATA files were taken out of the lane-2 pack `wp1w-dsid-rg.img` (Swedish UE C03 install, before UE-LOAD was run) with `ndtool -x`. They were copied into the private root copy `~/notis-lane/sx/swp4/root/USER-ENVIRONMENT/` only, with no .xat side files. `~/sintranx-test/root` was not changed. Kept in WSL `~/notis-lane/uefiles/`:

| File | Bytes | md5 |
|---|---|---|
| UE-LOAD.MODE | 1353 | ccf64672d85cea29d9bffdf203518ba8 |
| UE-ENABLE.MODE | 0 | d41d8cd98f00b204e9800998ecf8427e |
| UE-LOG-FILE.DATA | 0 | d41d8cd98f00b204e9800998ecf8427e |
| UE-USER-PROFILE.DATA | 208128 | 36a0f25470452c29869d2386b1528212 |
| BE-USER-PROFILE.DATA | 208896 | fe57aece9f1e4dd85f32c9f8de15432b |
| UE-TERM-PROFILE.DATA | 207104 | f5687d42fa44ef9f35b87f95bb323a83 |
| BE-TERM-PROFILE.DATA | 208896 | 5ba2111364e0194fc165a5a0a947b43c |
| UE-IS75B-POOL.DATA | 20480 | 25c220481fd778eed687760164f541f1 |

What happened, as SYSTEM on sintranx fd2d585 (md5 3326235d...):
- `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,` runs. The RT-loader part makes segment UESEG (216) and declares UEXPS. `dump-program-reent ue-menu-c` and `ue-pman-c` go through.
- **Next stop:** `dump-program-reent ue-run-c (user-environment)ue-run:prog` gives `DUMP-PROGRAM-REENTRANT: not done: ... a file whose open answers -47 (not measured)`. The same happens for ue-login, ue-func and ue-memain, and for `load-reentrant-segment ... ue-meutil`.
  - **Why the open fails, a set-up difference:** the test root's `USER-ENVIRONMENT` holds two files for each of those five names, the C03 one and an old Norwegian one: UE-RUN-NO-B02, UE-LOGIN-NO-B00, UE-FUNC-NO-B01, UE-MEUTIL-NO-B01, UE-MEMAIN-NO-B01. So the short name is ambiguous (-47 decimal = 57B). The lane-2 pack has only the C03 file for each. UE-MENU and UE-PMAN-MAIN have one file each and went through.
  - **What lane 2 does with an ambiguous name (nwp9, measured):** `DUMP-PROGRAM-REENTRANT NTEST-X (NOTIS)NOTIS-D` prints `AMBIGUOUS FILE NAME`, then `@`. `LOAD-REENTRANT-SEGMENT (NOTIS)NOTIS-D NTSEGX` prints the same. `DUMP-PROGRAM-REENTRANT NTEST-Y (NOTIS)NOSUCHPROG` prints `NO SUCH FILE NAME`. sintranx stops by name for these cases instead (core lane).
- Then `UE-FUNC-C START-PROFILE-MANAGER` gives `NO SUCH FILE NAME`, because ue-func-c was not dumped.
- Not compared: lane 2 did not echo the MODE file's lines on the terminal (nwp2, nwp8), while sintranx echoes every line. Whether the `,,,` parameters decide this is NOT VALIDATED.

## sintranx: UE-LOAD and the UE server with lane 2's UE folder layout (2026-12-24, run sx/swp5)

This is a measuring set-up again. It is the swp4 private root, plus the five Norwegian NO-B programs taken out of the private copy's `USER-ENVIRONMENT` (UE-RUN-NO-B02, UE-LOGIN-NO-B00, UE-FUNC-NO-B01, UE-MEUTIL-NO-B01, UE-MEMAIN-NO-B01, each with its .xat). Its UE folder then has one file per short name, as on the lane-2 pack. `~/sintranx-test/root` was not changed.

- `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,` now runs to the end. Every dump-program-reent and load-reentrant-segment line goes through. The messages left are SINTRAN's own answers for things not there yet (`NO SUCH NAME`, `SEGMENT NAME NOT DEFINED`), plus `ILLEGAL SEGMENT NAME` on `@unfix ueseg`. Lane 2 did not show the mode lines, so these could not be compared one by one.
- `UE-FUNC-C START-PROFILE-MANAGER` prints `UE P.server is started`, then `UE is started if no ERROR messages have yet appeared on this terminal`. Lane 2 printed the same in Swedish. UEXPS runs (MON log `UEXPS-20261224-152717-RT-1.LOG`).
- **Next stop: `UE-AUTOMATIC-LOGIN`,** which sintranx does not have yet (swp3). It is sent to the core lane and queued after its current pin. Until it is in, the UE login form cannot be reached on sintranx, and neither can NOTIS-WP.
- (The `UE-PMAN-C` line arrived as `E-PMAN-C`. The "press any key" prompt took the first letter, which is my driver's timing, not a sintranx difference.)

## Lane 2: what UE-AUTOMATIC-LOGIN sets, and what ESC runs (2026-12-24, carve L07 plus run l2/nwp10)

**The command routine, from the carve.** NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/`: command table entry 239 is `UE-AUTOMATIC-LOGIN`, routine `115537` = `UELGN` in segment `003-S3CP` (`003-S3CP.asm` line 28796). Reading its words:
- It reads the first parameter (all terminals) into `,B -174`, then the second (1 = on, 0 = off) into `,B -173`. A second value of 2 or more goes to the error message (MON 64).
- With "all" = N, it reads the terminal number into `,B -200`. A value of 0 there takes the caller's own terminal (from `,B -147`). It then calls 010376 (LOGPH) and 037572.
- With "all" = Y, it walks a terminal list and calls the per-terminal routine at `115322` for each, until an entry of -1.
- The per-terminal routine at `115322` sets or clears one bit, `BSET ONE/ZRO 130` (bit 13 octal = bit 11), in two places, according to `,B -173`:
  - a word read and written through `LDATX 2`/`STATX 2` at a table entry indexed by terminal (`MPY 125`);
  - word 25 (octal) of a second record, through the routines at 115466/115467.
- **NOT VALIDATED:** which datafields those two words are, and what 037572 does. This is read from the code only, with no trace.

**What ESC runs, run nwp10.** Same steps as nwp5: UE-LOAD, START-PROFILE-MANAGER, UE-AUTOMATIC-LOGIN N,1,1. Then `DELETE-REENTRANT UE-LOGIN-C`; LIST-REENTRANT then shows no UE-LOGIN-C. Then LOGOUT and ESC.
- The UE screen still comes up, with the header (`Vänta ...`, date, `ND-210518-C03`, the `U S E R  E N V I R O N M E N T` box).
- But the field line seen in nwp5 (`Användarnamn : Lösenord : Projektlösenord :`) does **not** appear. A Return gave no answer, and nothing more came in 60 s.
- So ESC on a UE terminal starts something other than the reentrant UE-LOGIN-C, which draws the header. The login fields need UE-LOGIN-C. **NOT VALIDATED:** which program draws the header (UE-RUN-C? or SINTRAN itself?), and how SINTRAN starts it at ESC. That needs a trace break on the ESC log-in path.

**What ESC does on a UE terminal, from the MON trace** (lane 2 runs nwp5 and nwp10, `emulator.err`; GMON/GRET lines, no breakpoint):
- **nwp5 (normal), lines 12323 to 12800:** the last program ends (0B at line 12323). Then only terminal waits (267B/347B at P=031372/031401) until ESC. After ESC, calls come from code with B=144200 and P 047227 to 065347. There is no program start (no 34B/312B/33B) in that stretch:
  - 122B ReserveResource ×2, 123B ReleaseResource, 13B ClearInBuffer, 71B DisableEscape, 113B GetCurrentTime ×2, 11B GetBasicTime;
  - then **MON 317B ExecuteCommand (UECOM) at P=065347, A=146034 D=020533 T=000002 X=145401**. No GRET follows, because the command runs.
  - Then a program starts: 315B LAMUFunction, 167B AttachSegment, 4B, 3B, 34B, 312B, 33B, 71B. That program then calls 321B from P=121156: A=3, 7, 6, 5, 1, 2, 1. Those are the UE login program's calls.
- **nwp10 (UE-LOGIN-C deleted):** the same 317B at P=065347 is followed by **50B OpenFile** (A=145707 D=177777 T=3), which skips with A=101B. Then 167B, 315B, and 117B ReadFromFile from P=070422 and P=002117. So the command takes a file when the reentrant program is not there.
- **Reading so far:**
  - At ESC, SINTRAN-side code (segment and routine NOT VALIDATED) runs one SINTRAN command through MON 317B. That command starts the reentrant UE-LOGIN-C.
  - **NOT VALIDATED:** the command text at A=146034 (it needs a memory read at the 317B). Which file the 50B in nwp10 opened. Which code prints the header. In nwp10 the header came out without UE-LOGIN-C running from its reentrant segment.
  - Next measurement: break at P=065347 (MON 317B) on lane 2 and read the string at A (146034), and the 50B name at A=145707 in the nwp10 case.

**The command text, measured (lane 2 run nwp11, after the WSL restart).** Same steps as nwp5 up to ESC, with `ND100X_GUEST_MON_DUMP=317@65347:<file>`: nd100x writes the level-1 program's memory at the first MON 317B given at P=065347. The data space (alternative page table) at A=146034 holds **`UE-LOGIN'`**, then zeros. The instruction space there has no page (177777).
- So at ESC on a terminal with the UE bit set, code on level 1 (P 047227 to 065347, B=144200) runs the SINTRAN command **`UE-LOGIN`** through MON 317B ExecuteCommand. Level 1 is where background programs and the command processor run. That this is SINTRAN's own command processor, and which user it is logged in as, is NOT VALIDATED.
- `UE-LOGIN` is a short name. With the reentrant UE-LOGIN-C there (nwp5), the command starts it. Without it (nwp10), the command opens a file with MON 50B and reads it. Which file is NOT VALIDATED; the name at 50B's A=145707 is not dumped yet.
- Who draws the header is still NOT VALIDATED. In nwp10 the header came out while the login fields did not.
- **Which user UE-LOGIN runs as (nwp5 trace).** The UE login program calls MON 143B ExecutionInfo again and again from P=100451. Every answer has X=000011. 143B's X out was measured above to be the logged-in user's index: NOTIS gave 12B on lane 2 and 17B on sintranx, SYSTEM gave 0. Index 011 on the lane-2 pack is **USER-ENVIRONMENT** (ndtool -u: `[011] USER-ENVIRONMENT`). So on lane 2, UE-LOGIN runs with USER-ENVIRONMENT as the logged-in user, on a terminal where nobody had logged in. That matches NDInsight `Operations/SINTRAN/USER-ENVIRONMENT-GUIDE.md` ("automatically logs in as SINTRAN user USER-ENVIRONMENT"). These calls gave T values other than 3; that X means the same with any T is read from these answers, not separately measured.

## DS, ID and RG reruns on sintranx 0a633a9 (2026-12-24)

These runs used a private copy of the binary built from sintranx 0a633a9 (md5 1a991a914ace1041b90551ebcc80aced, checked here). The items and set-up were the same as in sds1, sid1 and srg1. The runs are in WSL ~/notis-lane/sx/sds2, sid2 and srg2. The lane-2 runs compared are l2/ndsv9 (DS), l2/nida5 (ID) and l2/nrg1 (RG). All three installs get further than before.

| Install | sintranx stops at | Registers in | Lane 2 answers |
|---|---|---|---|
| DS | MON 317B ExecuteCommand `USER-STATISTICS NOTIS,(SYSTEM)TEMP-FILE-1D:TEMP`. ndmonlib: "USER-STATISTICS with the start of more than one user name: not measured". This comes after the questions on the database user and the domain user. | P=076076 A=000125 D=000001 T=000000 X=076067 B=000310 L=076206 | not measured yet: lane 2's answer to this command is still to be found in ndsv9 |
| ID | MON 50B OpenFile `(211093A00-EN-01D:FLOPPY-USER)IN-DS-ID-EN-A00:INIT` on the entered floppy. sintranx: "the host does not say which file ndfs:0/FLOPPY-USER/IN-DS-ID-EN-A00.INIT is (device and inode)". The name lookup works now; the host-side open fails. | P=103325 A=000524 D=000004 T=000003 X=000527 B=000677 L=004001 | skip, A=000102 (the file is opened) |
| RG | MON 50B OpenFile `(:)INST-RG-100-C:PROG'`, an empty directory and user part. sintranx: "a directory or user part of this length in (DIR:USER); what SINTRAN III answers was not measured". | P=103325 A=000660 D=000004 T=000003 X=000663 B=001033 L=004001 | P+1, A=000056 (error 56B); the install goes on with MON 66B |

- Routed: ID and RG to MON lane low; ID also to the core lane, because the stop is in the host file layer; DS to the core lane.
- That 56B is NO SUCH FILE NAME is NOT VALIDATED here; it is taken from the error number only.
- Core lane's reading of the ID stop: ndmonlib's `share_key` (mon_file_table.c) calls the host's `stat()` on the `ndfs:` path of a file inside a disc image. Only sintranx's file layer can open that path, so the open is refused. So the stop is ndmonlib's (MON lane low). I have not read that code myself; NOT VALIDATED by this lane.

## The DS stop: USER-STATISTICS with a name that starts two user names (lane 2 run nust1, 2026-12-24)

DS stops on sintranx at MON 317B `USER-STATISTICS NOTIS,(SYSTEM)TEMP-FILE-1D:TEMP`. ndmonlib stops there because `NOTIS` is the start of two user names, NOTIS and NOTIS-DS.

**Lane 2, the DS run (l2/ndsv9).** The command is the 6th MON 317B from DS-XCOM, at return address 076077 with A=000125 D=000001 X=076067. The 5th one is the NOTIS-DS check.
- During the command, SINTRAN makes MON 131B calls.
- The command returns P+1, with A, D, T and X as they were loaded.
- Nothing is printed on the terminal, and the install goes on with the question "Is there already a version of NOTIS-DS on this computer?".

**Lane 2, typed at @** (base wp1w-ds.img md5 b5eeb338e2f78058c6b72b5260a5a67f, which holds NOTIS as user 10 and NOTIS-DS as user 11; ND_WORK_USER=SYSTEM; run in WSL ~/notis-lane/l2/nust1, commands in the scratchpad file notis-nust1.cmds):

| Typed | Lane 2 output |
|---|---|
| `USER-STATISTICS NOTIS,TERMINAL` | two blocks, in user-index order: `USER 10 : PACK-ONE:NOTIS` (CREATED 00.00.00  ?0, 1950; LAST DATE ENTERED 09.40.10  DECEMBER 16, 1988; PUBLIC READ; FRIEND READ, WRITE, APPEND; OWN READ, WRITE, APPEND, COMMON, DIRECTORY; 8188 PAGES USED OUT OF 9400 PAGES; MAXIMUM NUMBER OF FILES : 256), then `USER 11 : PACK-ONE:NOTIS-DS` (CREATED 09.36.22  DECEMBER 16, 1988; LAST DATE ENTERED 09.36.45; PUBLIC NONE; FRIEND and OWN READ, WRITE, APPEND, COMMON, DIRECTORY; 1 PAGES USED OUT OF 400 PAGES; 256) |
| `USER-STATISTICS NOTIS-DS,TERMINAL` | the USER 11 block only, which shows that an exact name gives one user |
| `USER-STATISTICS NOT,TERMINAL` | the same two blocks as NOTIS |
| `USER-STATISTICS NOTIS,(SYSTEM)TEMP-FILE-1D:TEMP` with no such file | CR LF, `NO SUCH FILE NAME` |
| `SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-1D:TEMP"`, then the same command | nothing on the terminal; the file is FILE 97 `(PACK-ONE:SYSTEM)TEMP-FILE-1D:TEMP;1` |
| `SET-TEMPORARY-FILE "(SYSTEM)NOTIS-UST2:TEMP"`, `USER-STATISTICS NOTIS-DS,(SYSTEM)NOTIS-UST2:TEMP` | nothing on the terminal; FILE 104 |

**The file's bytes** (taken off with ndtool -x into nust1/back):
- TEMP-FILE-1D.TEMP: 829 bytes, md5 ce9a7e2bddd9a80e51fcda7bc782eaab. It holds both blocks, the same text as on the terminal: 16 lines, each ending CR LF (8D 0A), with even parity on every byte. It starts `55 53 C5 D2 A0 B1 30 A0 3A A0` ("USER 10 : ") and ends `... B2 35 36 8D 0A` ("256" CR LF).
- NOTIS-UST2.TEMP: 428 bytes, md5 9e06dafda64259f50a0584e6909a0100, the NOTIS-DS block only.
- Before the file, the terminal output starts with CR LF, as in round 39. Whether the file also starts with CR LF: the file's first byte is 55 ("U"), so no.

**Carve (L07 USEST 145376B, 006-S3FS, disassembled from the 006-S3FS.npl words with NDInsight nd100_disasm.py).**
- One loop goes over the user entries: 74,B is counted up with MIN, and 75,B steps by 30 octal per entry, from 145444 to 145550.
- For each entry, the code tests bits 15, 11 and 12 of word 0 and compares the name through JPL I (145577) with T=16. A user that fits is printed through JPL I (145605) at 145542, and the loop goes on to the next entry.
- I found no branch that stops or answers differently when a second user fits. The names of the called routines and the meaning of the bits are NOT VALIDATED. The measurement above agrees with this reading: every user whose name starts with the given text is printed.

**For ndmonlib:** with the start of more than one name, list every user that fits, in user-index order, each with the same block as a single user. This goes to the terminal or to the file, and lane 2 shows no extra or different line. Sent to MON lane low.

## Lane 2's calls after today's stop points, DS, ID and RG (2026-12-24)

All three lane-2 runs went to the end of the install with ND100X_GUEST_MON_TRACE on:
- DS (l2/ndsv9) ends with "Delete the file (SYSTEM)DS-INSTALL:XCOM".
- ID (l2/nida5) ends with "Ignore the message NO SUCH FILE NAME!".
- RG (l2/nrg1) ends with "E N D".

So no new machine run was needed.

The call lists are in `docs/measurements/notis-lane-calls-2026-12-24/`, as ds-, id- and rg-program-calls.txt. Each file holds every [GMON]/[GRET] pair after today's stop point:
- DS from the 6th 317B of DS-XCOM, emulator.err line 16804;
- ID from the first 50B at P=103325 A=000524, line 11205;
- RG from the first 50B at P=103325 A=000660, line 12217.

Two kinds of call are left out:
- calls with B at 140000 or above, which is SINTRAN's own level-1 code: the command processor at B=1442xx to 1465xx, for example the 131B calls during a USER-STATISTICS and the only 261B calls;
- the terminal byte calls 1B, 2B and 66B.

That B tells a program apart from SINTRAN's own level-1 code is NOT VALIDATED: it is read from the B values in these traces.

| Install | Lines | Call numbers in the list (count) |
|---|---|---|
| DS | 10057 | 0 3 4 11 12 13 16 33 34 41 43 44 50 54 57 62 64 70-76 104 117 120 134 143 164 200 206 213 214 215 220 241 242 244 250 254 256 257 262 263 267 300 312 317(88) 321 341 347 |
| ID | 12747 | as DS without 254 257 263 300, plus 30 113 216 221 230 237 245 251 252 272 274; 317(44) |
| RG | 11962 | a subset of DS's numbers, plus 113; 317(72) |

- **Whether every 317B command returns P+1 with A unchanged is NOT VALIDATED.** I wrote that here at first, but the call lists hold only 3 `[GRET 317B]` lines for DS, 3 for ID and 1 for RG. The trace drops the return of any call that waits, so the other returns were never seen. (Correction pointed out by MON lane high.)
- **The 317B command texts are NOT in these lists.** The trace prints registers only. The texts can be read only with ND100X_GUEST_MON_DUMP, one call per run, through ..._DUMP_NTH. The sintranx MON logs show the texts up to each stop, and they agree with lane 2's order up to the stop (DS: the 5th and 6th are USER-STATISTICS).
- **Every call number in the lists has a handler file in ndmonlib (0b17934, src/handlers).** The number alone does not say whether the form used here is built; the next sintranx run shows that.

## Reading the 317B command text on lane 2 with the debugger (2026-12-24, run l2/ndsd1)

- **Where the text is.** A DAP instruction breakpoint at the MON 317B instruction 076076B (level 1, condition `PIL == 1 && [0x7C3E] == 0xD6CF && A == 0x55`) stopped at DS's first 317B. The command text is in the caller's data space at the address in A (000125B), read with `dspace:0x55@1`, and it ends with an apostrophe. The first DS command: `SET-FILE-ACCESS (SYSTEM)TEMP-FILE-1D:TEMP,RWACD,RWACD,RWACD'`. This agrees with the nwp11 dump, where the UE-LOGIN text was also at A in data space.
- **Why the run was stopped.** The dap-debugger tools keep one connection shared by every agent. Another agent connected to its own machine meanwhile, and the next continue went to that machine. The run was stopped by its PIDs. Reading all the texts needs the debugger to one agent for the length of each run; asked of the coordinator.

## All 88 DS 317B command texts from lane 2 (2026-12-24, run l2/ndsd3)

The full list, in order, is in `docs/measurements/notis-lane-calls-2026-12-24/ds-317-texts.txt`.

- I used the debugger method in the section above, with a command file that waits for each question to appear on screen instead of sending at fixed times. Breakpoint stops no longer put the run out of step. The install ran to "The installation of NOTIS-DS for ND-500 version C02 completed."
- The trace has 88 `[GMON 317B]` lines with P=076077. I read 87 texts. I missed number 53 because I continued twice without reading in between. By the pattern it is the SET-FILE-ACCESS for `(NOTIS)DS-BDSEG-C02:BPUN`, but that is NOT VALIDATED.
- Text 21 is `USER-STATISTICS NOTIS,(SYSTEM)TEMP-FILE-1D:TEMP`, today's sintranx stop point (fixed in ndmonlib 3a282e9, M216). After it come:
  - LIST-DIRECTORIES-ENTERED and DIRECTORY-STATISTICS;
  - CREATE-FRIEND and SET-FRIEND-ACCESS;
  - DELETE-FILE;
  - for each floppy: ENTER-DIRECTORY, then CREATE-FILE, SET-FILE-ACCESS and COPY-FILE for each file, then CLEAR-DEFAULT-DIRECTORY and RELEASE-DIRECTORY.

## The DS friend and directory commands typed at @ on lane 2 (2026-12-24, run l2/nfr1)

Lane 2, logged in as SYSTEM, on the pre-DS base (wp1w.img), with floppy 210691C02-EN-01D in unit 0. The screen is in `notis-lane-calls-2026-12-24/nfr1-transcript.txt`. The TEMP files are dumped byte for byte in `nfr1-temp-files-hex.txt`. Each line of the TEMP files is in even parity and ends in CR LF.

| Typed | Lane 2's answer |
|---|---|
| CREATE-FRIEND SYSTEM (as SYSTEM) | ATTEMPT TO CREATE YOURSELF AS FRIEND, twice; the friend list is not changed |
| SET-FRIEND-ACCESS SYSTEM RWACD | NO SUCH FRIEND |
| CREATE-FRIEND NOTIS | no text; LIST-FRIENDS then shows FRIEND 1 : NOTIS, ACCESS : READ |
| CREATE-FRIEND ZZNOSUCHU | NO SUCH USER NAME IN MAIN DIRECTORY |
| SET-FRIEND-ACCESS ZZNOSUCHU RWACD | NO SUCH USER NAME |
| SET-FRIEND-ACCESS NOTIS-DS RWACD (no such user on this base) | NO SUCH USER NAME |
| LIST-DIRECTORIES 210691C02-EN-01D,TERMINAL | `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210691C02-EN-01D` |
| LIST-DIRECTORIES ,TERMINAL | the pack (DIR INDEX 0) and the floppy (DIR INDEX 40) |
| the same two to a TEMP file | the same text, 60 and 105 bytes |
| DIRECTORY-STATISTICS 210691,TERMINAL | the floppy: 1 PAGES UNRESERVED AND 53 PAGES UNUSED OUT OF 616 PAGES, MAXIMUM UNUSED CONTIGUOUS AREA ON DIRECTORY 29 PAGES. The shortened name is taken. |
| CLEAR-DEFAULT-DIRECTORY 210691C02-EN-01D (entered) | no text, twice; LIST-DIRECTORIES-ENTERED shows the same two lines as before |
| CLEAR-DEFAULT-DIRECTORY ZZNOSUCHDIR | DIRECTORY NOT ENTERED |
| LIST-DIRECTORIES 210691C02-EN-01D,TERMINAL after RELEASE-DIRECTORY | only an empty line |
| CLEAR-DEFAULT-DIRECTORY 210691C02-EN-01D after RELEASE-DIRECTORY | DIRECTORY NOT ENTERED |

- LIST-DIRECTORIES is no command of its own. It is LIST-DIRECTORIES-ENTERED shortened (L07 command table entry 139), and a directory name in its first field limits the list to that directory.
- Because SYSTEM may not be its own friend, DS's text 24 (CREATE-FRIEND SYSTEM) cannot have run as SYSTEM. Which user the installer was on at that point is NOT VALIDATED.

## All 45 ID 317B command texts from lane 2 (2026-12-24, runs l2/nid6 and l2/nid7)

These were read with the same debugger method as the DS texts. The full list, in order, is in `notis-lane-calls-2026-12-24/id-317-texts.txt`. There are 45 texts, not 44. Texts 1-16 came out the same in both runs.

- **Short command names:** the installer uses several shortened names, which the command processor has to accept: `DISABLE-ESCAPE-FUNC`, `SET-FIL-ACC`, `DEFINE-TERM-HANDL`, `DEL-FIL`, `DELET-FILE` and `SET-PERMANENT-OPE`.
- **Directories:** `LIST-DIRECTORIES 211093A--01D,(SYSTEM)TEMP-FILE-1D:TEMP` comes before floppy 1 is released. `LIST-DIRECTORIES 211093A--02D,...` and `LIST-DIRECTORIES ,...` are asked before floppy 2 is in. Then come `ENTER-DIRECTORY 211093A--02D,FLOPPY-DISC-1,0` and, straight after it, `RELEASE-DIRECTORY 211093A--02D`.
- **Copies:** the NOTIS program files (DS-LIST-EN-C01:PROG, NOTIS-ID-EN-B01:PROG, ID-UTIL-EN-B01:PROG) were copied with no 317B COPY-FILE. How they were copied is NOT VALIDATED. The only COPY-FILE texts after text 9 are `COPY-FILE (NOTIS)DS-LOAD-EN-C01:LIST (SYSTEM)TEMP-FILE-1D:TEMP` and the same for ID-LOAD-EN-B01.
- **End of the run:** `DELETE-FILE (SYSTEM)TEMP-FILE-1D:TEMP` comes after `CLOSE-FILE 102`. The run ends with `DEL-FIL IN-DS-ID-EN-A00:XCOM` and `DELET-FILE IN-DS-ID-EN-A00:PROG`. The last lines on the console are "Ignore the message NO SUCH FILE NAME!", then NO SUCH FILE NAME, then `@`.

### The "Press CR" screens that swallow a CR (lane 2)

**Where it happens:** on the ID installer's "Press "CR" to continue" screens, after the IN-DS-ID-EN-A00:INST and LOGG message screens.

**What was measured:**
- In runs nid6 and nid7, a CR typed by a REGEX line of lane2-commands.sh (nd-session.sh `send`, `printf '%s\r'`) never moved a screen on, not even after a 3-second SLEEP first.
- A CR typed with nd-session.sh `keys "\r"` moved the screen on every time: 6 screens and 4 menu defaults in nid7.

**NOT VALIDATED:** the cause. Both ways write a CR to the console. Whether `send` writes something else too is not checked. This is a lane-2 typing question, not yet a sintranx difference.

## sintranx DS rerun on ~/m5-sxpin: first difference is RT-LOADER's DUMP-SEGFILE-BITMAP (2026-12-24, run ~/notis-lane/sx/sds4)

**Setup:**
- sintranx ~/m5-sxpin (md5 35aa78d587bf49ef2b79a8fcca348192, sintranx cf38678, ndmonlib 789670f), on a private copy of ~/sintranx-test/root.
- The answers are lane 2's from run l2/ndsd3: Yes, Yes, N, the default, the default, N.
- An earlier run, sx/sds3, had one answer too few, which shifted every later answer, so it does not count.

**The old stop is gone:** the earlier sintranx run (sx/sds2) stopped at 317B `USER-STATISTICS NOTIS,(SYSTEM)TEMP-FILE-1D:TEMP` ("not built here"). On m5 the installer checks user NOTIS and goes on.

**The same on both sides:** both get as far as "Is there already a version of NOTIS-DS on this computer?" N, then "This system requires 1114 pages on the segment files." and "Please wait ... checking for space on the segment files".
- sintranx prints one extra line before them: "Giving PACK-ONE:NOTIS 8106 pages.". This comes from the test root's user NOTIS having fewer pages than the one on lane 2's pack. It is a difference in the root, not in sintranx.

**First difference:**
- **Lane 2:** prints `Segment files OK!` and goes on to copy the floppies.
- **sintranx:** prints `@` with no message, and the installer has ended. In the MON log the XCOM program first writes the mode file `(SYSTEM)X-COM-001:MODE`. Then it opens that file as the mode input, with `(SYSTEM)TEMP-FILE-1D:TEMP` as the output. Then come 12B with an empty text, 72B, and 0B LEAVE.
- **The mode file**, the same on both sides because the installer writes it:
  ```
  @SCHEDULE 503
  @RT-LOADER
  DUMP-SEGFILE-BITMAP,,,,
  EXIT
  ```
- **What sintranx wrote to TEMP-FILE-1D:TEMP** (218 bytes):
  ```
  *DUMP-SEGFILE-BITMAP,,,,
  RT-LOADER: the command DUMP-SEGFILE-BITMAP is not built
  EXIT
  ILLEGAL COMMAND
   *** BATCH JOB ABORTED ***
  ```
- **The cause:** sintranx's RT-LOADER has no DUMP-SEGFILE-BITMAP command. The installer reads the bitmap from the TEMP file to check the segment-file space.
- **Not saved on lane 2:** lane 2's TEMP file for this step. The installer overwrote it later, and back/ holds the XMSG-COMMAND output of a later step. So the bitmap text lane 2 printed is NOT VALIDATED here.
- **Also NOT VALIDATED:** what "EXIT" then "ILLEGAL COMMAND" means. It suggests sintranx's RT-LOADER had already ended at the unbuilt command, so EXIT went to the command processor.
- **Owner:** MON lane low: M220, plan Question 70 (what sintranx prints for segment files 0-2), queued for Ronny.

## RG on lane 2: DUMP-SEGFILE-BITMAP, the default directory, and all 73 RG 317B command texts (2026-12-24, run l2/nrg3)

**Setup:** base wp1w-dsid.img (md5 a9b749a9d90040a9de9edceedabfc810), floppy rg-c02, as SYSTEM, with the debugger breakpoint on 317B.
- **Hand typing:** the language answer `EN` and the final "Hit CR" were typed with `keys`.
- **Other hand steps:** the debugger needed one continue after attaching before the machine ran. A first try without it timed out with 0 instructions run.

### RT-LOADER DUMP-SEGFILE-BITMAP (for sintranx S126 / ndmonlib M220)

These files are in `notis-lane-calls-2026-12-24/` and are kept byte for byte by a `.gitattributes` in that folder:

| File | What it holds | Size and md5 |
|---|---|---|
| `rtl-dump-segfile-bitmap-screen.txt` | the console, CR LF, from `@RT-LOADER` through `EXIT` | 313 lines, md5 ac4ff00933ef8707a5780ad87c814d77 |
| `rtl-bitmap-file-0.SYMB` | `DUMP-SEGFILE-BITMAP 0,"ZQBMAP0:SYMB"` | 5134 bytes, md5 8e084ccf9f4266c93bebdd30c2d3a7a6 |
| `rtl-bitmap-file-all.SYMB` | `DUMP-SEGFILE-BITMAP ,"ZQBMAPA:SYMB"` | 6240 bytes, md5 def55336a0d0c434c0a9935358310077 |

The two .SYMB files were extracted with ndtool and have no parity bit set.

**What each form prints:**
- **`DUMP-SEGFILE-BITMAP,,,,`**, the DS job's own form, and **no parameters** with both questions (`SEGMENT FILE NO.: `, `OUTPUT FILE: `) left blank:
  - every segment file, each headed `SEGMENT FILE NO:  n`;
  - rows of an octal page offset, right-aligned in 6, then 8 six-digit octal words, each with one space before it;
  - three totals, octal and right-aligned;
  - then a blank line, `SEGMENT FILE NO.   3 NOT DEFINED`, and a blank line.
- **`0,TERMINAL`:** segment file 0 only, after two blank lines, with no header line.
- **To a file:** nothing on the screen; the next `*` comes at once.
- **`EXIT`:** a blank line, then `@`.

**The totals on this pack:**

| Segment file | Pages | Free | Longest free run |
|---|---|---|---|
| 0 | 23420 | 74 | 35 |
| 1 | 764 | 177 | 177 |
| 2 | 1750 | 1750 | 1750 |

**NOT VALIDATED:** that the free counts agree with the zero bits in the map.

### The default directory, typed at @ as SYSTEM (`rg-default-directory-screen.txt`)

- **The two commands:** `SET-DEFAULT-DIRECTORY 210193C02-EN-01D` and `CLEAR-DEFAULT-DIRECTORY 210193C02-EN-01D` print nothing.
- **The directory list:** LIST-DIRECTORIES-ENTERED is the same before and after each: `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE` and `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210193C02-EN-01D`.
- **New files:** `CREATE-FILE ZQDEFn:DATA,0` makes `(PACK-ONE:SYSTEM)ZQDEFn:DATA;1` in all three states: before, after CLEAR, and with the default set. `LIST-FILES (210193C02-EN-01D:FLOPPY-USER)ZQDEFn` lists nothing.
- **A bare name:** `FILE-STATISTICS INST-RG-100-C02,TERMINAL` names a file that exists only on the floppy. It prints nothing at all, with the default set and after it is cleared: no file line and no error text.
- **NOT VALIDATED:** why it prints nothing. No MON trace was read for it.

### The 73 RG 317B texts (`rg-317-texts.txt`)

**The pattern for each file:**
1. `CREATE-FILE (:)NAME:TYPE 0` (the user is empty, `(:)`);
2. `SET-FILE-ACCESS`;
3. `RENAME-FILE (:)NAME:TYPE NAME-C02:TYPE`;
4. `COPY-FILE (:)NAME-C02:TYPE (210193C-EN-01D:FLOPPY-USER)NAME:TYPE`;
5. `SET-FILE-ACCESS ...,,,RWACD`.

**Other commands it uses:**
- LIST-TERMINATION-HANDLING, DEFINE-TERMINATION-HANDLING with `?/CONT`, and NEXT-TERMINATION-COMMAND twice, the second time with the text `NO TERMINATION DEFINED!`;
- LIST-OPEN-FILES, LIST-USER, LIST-FILES and LIST-DIRECTORIES-ENTERED into `(SYSTEM)INSTALL-RG-C:TEMP`;
- RELEASE-DIRECTORY 210193C-EN-01D.

**Names in the texts:**
- The floppy is named by a short form: `210193C` and `210193C-EN-01D`, not `210193C02-EN-01D`.
- The last text is `CLOSE 000000B`.

This list has not yet been checked against ndmonlib's ND-100 70B door.

## NOTIS-DS D04 install on sintranx m27 against boot 389 (2026-12-27, run ~/notis-lane/sx/sds1)

sintranx m27 (md5 3d7bee95), a private copy of `~/sintranx-test/root`. Boot 389's answers (row MLB113E) and its three
floppies: 210691D04-XX-01D (73abcb7e), -XX-02D (fd949346), -NO-01D (6c63dc47), copies in `~/notis-lane/fl/ds-d04-*`.
Boot 389's base pack is wp1w-ds (b5eeb338), not Ronny's root.

- **The same on both:** the log-in steps, directory index 40 for the floppy, "Start Installation", the two copies,
  the banner, every question in the same order, "checking user NOTIS-DS", the split note, DDBTABLES not copied, the
  copies of DS-SEG1-D04 and DS-SEG2-D04, and "Remove floppy 210691D04-XX-01D".
- **Root data, no action:** after "Do you want it to be deleted ... N", sintranx prints "Giving NOTIS 8136 pages."
  and boot 389 does not. Ronny's root has NOTIS at `pages_reserved 0`, `pages_used 7236` (USERS.JSON). The installer
  reads `<_PAGES_LEFT(DSMUSER)>` (DS-XCOM-A06 MON log, line 8286) and gives the space. Boot 389's pack has another
  NOTIS quota. This is not a MON-call difference.
- **First difference:** where boot 389 goes on to "Insert floppy 210691D04-XX-02D", sintranx stops at MON 317B
  ExecuteCommand, P=076076, with the line `LIST-DIRECTORIES ,(SYSTEM)TEMP-FILE-1D:TEMP`. ndmonlib 8ed4199
  (`list_dirs_from_program`) skips the spaces, then takes the comma as the one that ends the command word. Here the
  space has already ended it, so one field is left and the call stops by name ("through 70B with other than a
  directory name and an output file: not measured"). At @ on lane 2, `LIST-DIRECTORIES ,TERMINAL` lists every entered
  directory (run l2/nfr1, the section above). Lane: MON lane high (317B).
- **The user after the stop:** sintranx's WHO-IS-ON shows terminal 1 as NOTIS; boot 389's shows SYSTEM. The
  installer's ENTER is MON 242B OldUser then 241B NewUser (DS-XCOM-A06 log #3262 and #3264). Boot 389 makes the same
  241B at P=074012, 43 times. The stop ended the installer while it was entered as NOTIS. What real SINTRAN does with
  the user when a program ends after a NewUser is not measured. Lane: MON lane high (241B, 242B).
- **Also:** `FILE-STATISTICS (NOTIS)DS-SERVICE-D04:PROG` stops by name on sintranx: "the pages of an indexed file are
  not kept".

## NOTIS-RG C02 install on sintranx m27 against boot 298 (2026-12-27, run ~/notis-lane/sx/srg1)

Floppy 210193C02-EN-01D (copy ~/notis-lane/fl/rg-c02, md5 fb0926f2). Rows as on boot 298: MOUNT, SET-TERMINAL-TYPE ,93,
ENTER-DIRECTORY,,FLOPPY-DISC-1,0, then (210193C02-EN-01D:FLOPPY-USER)INST-RG-100-C02 [V, transcript.bin].

Both sides print the banner "Installation of NOTIS-RG & NOTIS-RP version C on ND-100" and "Initializing ... WAIT approx.
60 seconds". **First difference: call #406, MON 244B GetDirEntry for directory 50B (the entered floppy)** [V]:
- lane 2 (b298-emulator.err line 12619): `[GMON 244B] P=074100 A=000667 D=000027 T=000050 X=000667 B=001141 L=004001`,
  `[GRET 244B] skip A=000003 D=000027 T=000050 X=000667`; the next call is 245B at P=074116.
- sintranx (monlog INST-RG-100-C02-20261227-050936-T1-1.LOG #406): in A=000667 D=000027 T=000050 X=000667 L=004001
  B=001141, the same registers; out A=000000, "stopped: ... the host gives no directory record for an entered directory".
This is the same 244B stop as for directory 50B in the UE installs (b248, b263). It waits on Q67 (M207), parked for Ronny (244B for
entered directories). After the stop, the program's later answers (EN, C) went to the command processor ("AMBIGUOUS
COMMAND"). Nothing beyond 244B is learned from this run.

## NOTIS-DRAW B04 and NOTIS-BG C04 install on sintranx m27 against boot 217 (2026-12-27, run ~/notis-lane/sx/sdi1)

No floppy: the products' own mode files, `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,` then `MODE (NOTIS)BG-100-DUMP-C:MODE,,`,
then LIST-REENTRANT, as on boot 217 (row NOTIS-INST1) [V, transcript.bin]. **No stop; both mode files run to the end.**
The four subsystems are made on both sides with the same START/RESTART: NOTIS-DRAW-B 0B/1B, NOTIS-BG 0B/1B,
BG-PROD-EN-C 0B/1B, BG-RAST-C 11B/1B.
Differences, all from the set-up (the test root already holds these subsystems, base8 does not) [V]:
- DELETE-REENTRANT NOTIS-DRAW-B / NOTIS-BG: real "NO SUCH NAME"; sintranx says nothing (the name exists there).
- RT-LOADER CLEAR-SEGMENT NDR1B-3B, BGEN1C-2C, PREN1C-3C: real "SEGMENT NAME NOT DEFINED" then Y; sintranx asks
  `CLEARING "REENTRANT-SUBSYSTEM" SEGMENT? Y`. NDR0B, BGEN0C, PREN0C: "SEGMENT NAME NOT DEFINED" on both.
- Segment numbers: real 132B/136B/141B/145B, sintranx 134B/140B/143B/147B (different free segments on the two packs).
To compare the RT-LOADER answers on the same footing, the run needs a root without these subsystems [OPEN].

## INSTALL-DS-C C02 on sintranx m27 against lane-2 run l2/ndsv9 (2026-12-27, run ~/notis-lane/sx/sdc1)

Same answers as sds11. The installer runs to "Please wait ... checking for space on the segment files", then its
13th MON 317B runs the command `DS-XCOM DS-INSTALL-C` (call #217, in A=000602 D=000001 T=0 X=001214 L=001351 B=000765,
the same registers as lane 2's 13th 317B at emulator.err line 11122) [V]. Both sides then run (SYSTEM)DS-XCOM-A05:PROG
(the X-COM interpreter) on DS-INSTALL-C:XCOM. Real prints "Segment files OK!" and starts copying; sintranx prints only
"@" and DS-XCOM ends with MON 0B after 3134 calls.
Comparing DS-XCOM's calls (sintranx root/MON-LOG/DS-XCOM-A05-20261227-051945-T1-2.LOG against the lane-2 calls whose
P is one of DS-XCOM's return addresses) [V]:
- the first 1937 calls are the same calls at the same addresses;
- the first register difference inside the program is call #1920, MON 66B InBufferSpace at P=103357: D=000031 on
  sintranx, D=000025 on lane 2 (A, T, X the same). That D is an input register 66B does not use, so it is the program's
  own data at that point (NOT VALIDATED);
- the paths split at call #1938: lane 2 makes 117B at P=103567 (in A=000414 D=000377 T=020267 X=000414, line 15927),
  sintranx makes another 66B at P=103357.
This is the same split as in UE-INSTALL-C01's X-COM run (117B@103567 against more 66B; M236, MON lane low), so DS C02
waits on that item. Also seen: DS-XCOM's first three calls start with A=000602 D=000001 on lane 2 (the 317B caller's
registers) and A=0 D=0 on sintranx; whether that matters is NOT VALIDATED.

## IN-DS-ID-EN-A00 on sintranx m27 against lane-2 run l2/nida5 (2026-12-27, run ~/notis-lane/sx/sia1)

Same answers as sid16. First visible difference, in the installer's environment checks [V]: lane 2 prints
"Subsystem BACKUP-SYSTEM exist." (transcript line 502); sintranx prints "ERROR: The subsystem BACKUP-SYSTEM is not
found." Lane 2's pack has the reentrant subsystem BACKUP-SYSTEM-I (boot 217's LIST-REENTRANT shows the same kind of
pack); the sintranx test root has none (LIST-REENTRANT in run sdi1 lists no BACKUP-SYSTEM). So this is a set-up
difference. How the installer looks for the subsystem was not traced (no 322B in the logs) [OPEN]. Next for ID: a root
copy with BACKUP-SYSTEM loaded, or run after a Backup-System install (boot 244, INST-BASY-I05).

**Correction to the DS C02 (sdc1) split, from MON lane low's comparison of calls #1-#1919 (mlow-cmp236.py)** [V by MON
lane low, not re-run by this lane]: the first different answer is earlier than #1920. At #1918, 44B GetUserEntry
"NOTIS-DS'", sintranx answers skip (user found), lane 2 answers P+1 with A=047B (no such user). The ndsv9 pack has no
user NOTIS-DS; the sintranx test root has it (see "Set-up difference: the sintranx test root already has user
NOTIS-DS" above). Also #1277, 62B on the file at X=515B: D=35B against 33B. That file is (SYSTEM)TEMP-FILE-1D:TEMP, written by
DS-XCOM's own #1257, 317B "LIST-TERMINATION-HANDLING,B,(SYSTEM)TEMP-FILE-1D:TEMP" (text "NO TERMINATION DEFINED!"),
so the difference is that command's output length, not root data; MON lane high takes it. (A third item, #1123
117B, was withdrawn by MON lane low: a log-pairing error.) So the
117B/66B split at #1938 follows a set-up difference and is not yet evidence for M236. Next: same users and files on
both sides, then run again.

## INST-BASY-I05 (Backup-System I05) on sintranx m28 against boot 244 (2026-12-27, run ~/notis-lane/sx/sbs1)

Floppy 210337I05-XX-01D (md5 39598299, from the archive), private root copy, same answers as boot 244 [V,
transcript.bin]. The same steps as real up to and including `DUMP-PROGRAM-REENTRANT BACKUP-SYSTEM-I (UTILITY)BACKUP-SYS-I`
(LIST-REENTRANT afterwards shows BACKUP-SYSTEM-I, 0B/1B, segment 213B). **First stop: inside the installer's mode job
`@MODE (SYSTEM)BACKUP-LOAD-I:MODE "BACKUP-LOAD-I:OUT"`, at `@LOOK-AT SEGMENT DMASEG`** (its "patch 2"): sintranx prints
"LOOK-AT: not done: LOOK-AT is not built yet ... (question Q125)"; the next line `10/1` gives ILLEGAL COMMAND and the
batch job is aborted (root/SYSTEM/BACKUP-LOAD-I.OUT). Real goes on to the termination-handling note, "Press RETURN" and
"<< Installation finished >>". Waits on Q125. Before that point the mode job's RT-LOADER part ran (DMASEG made as
segment 216). The four `@abort dmasl/dmafr/dmato/dmasrv` lines give ILLEGAL PARAMETER on sintranx; what real prints there
is not read yet [OPEN].

## INSTALL-DS-C C02 again on m28, root copy without user NOTIS-DS (2026-12-27, run ~/notis-lane/sx/sdc2)

Root: a private copy of the test root with the NOTIS-DS folder and its USERS.JSON entry taken out (14 files; the list is
in ~/notis-lane/sx/rds-base/NOTIS-DS-files-removed.txt). Answers as on lane 2, with Enter for the 400 pages [V].
- The installer now prints "Creating user NOTIS-DS ...", "needs at least 70 free pages" and asks for the pages, as on
  lane 2; DS-XCOM's #1918 44B GetUserEntry now answers P+1 A=000047B, as on lane 2.
- **The #1938 split is gone.** The paths now split at **#2323**: lane 2 makes 43B at P=103173 (emulator.err line 16725,
  in A=000103 D=000007 T=000103 X=000312 B=000503); sintranx makes another 66B at P=103357. The first register
  differences after #1918 are 66B D values from #2317 (sintranx D=1, lane 2 D=7). The #1277 file length (35 against 33)
  is still there; MON lane high has it. The screen is unchanged: "@" after the segment-file check.

## IN-DS-ID-EN-A00 on m28 in the root left by the Backup-System run (2026-12-27, run ~/notis-lane/sx/sia2)

Root: a copy of run sbs1's root (BACKUP-SYSTEM-I loaded). Same answers as sid16 [V, transcript.bin].
- The BACKUP-SYSTEM check now passes as on lane 2: "Subsystem BACKUP-SYSTEM exist.", then "User SYSTEM has enough free
  pages." and "User NOTIS has enough free pages.", the same as l2/nida5.
- **First visible difference:** lane 2 goes on with "There is enough continous pages free on SEGFILE.", "There is
  enough free segments.", the two free-files checks, "The environment is OK." and the MAIN INSTALLATION MENU. sintranx
  prints nothing more: the check program (the 4th program of the run, root/MON-LOG/IN-DS-ID-EN-A00-20261227-054934-T1-4.LOG,
  1248 calls) ends with MON 70B CallCommand and 0B, and the later answers go to @ ("AMBIGUOUS COMMAND" for N).
- The MON call where the two part has not been found [OPEN]. Matching that program's calls against nida5's
  emulator.err by return address puts its start at line 21128 and a path difference already at its call #53 (2B on
  sintranx, 66B at P=103357 on lane 2, line 21371); that early point may be another program on lane 2 with the same
  addresses (NOT VALIDATED).
- **The parting call, matched by program (2026-12-27).** The lane-2 trace line has no RT description or terminal
  field, so programs were told apart by their start and end: each of the installer's background programs starts with
  34B at P=103724 and ends with 0B at P=104321, and the D at the 0B is the same on both sides for each (156B, 45B,
  75B, 107B). The 4th program is lane-2 lines 48488-51301. Calls from other programs inside that window (base register
  B of 10000B or more, and the SINTRAN-internal 113B/131B) were left out. On that one program [V]:
  - the first different ANSWER is call #127, 62B GetBytesInFile at P=103341 on file 103B: sintranx 243B bytes, lane 2
    245B (line 48877). The file is (PACK-ONE:SYSTEM)TEMP-FILE-1D:TEMP (opened at #117);
  - that file holds the output of the installer's mode job, and on sintranx it ends with
    `*DUMP-SEGFIL-BITMAP,,,` / `RT-LOADER: the command DUMP-SEGFILE-BITMAP is not built` (root/SYSTEM/TEMP-FILE-1D.TEMP).
  So the SEGFILE check fails on the RT-LOADER command DUMP-SEGFILE-BITMAP, the same gap as the DS rerun sds4 above
  (2026-12-24); it waits on Q70 (M220). The program then leaves its check loop early (66B D values part from #208, paths from #240).

## NOTIS-DS D04 on sintranx m29 against boot 389 (2026-12-27, run ~/notis-lane/sx/sds21)

m29 (md5 cf3fda6b) has the 317B LIST-DIRECTORIES fix; the same floppies and answers as sds1 [V, transcript.bin].
- The 317B stop of sds1 is gone. The install now gets through the questions, copies DS-SEG1-D04 and DS-SEG2-D04, takes
  floppy 210691D04-XX-02D and copies DS-SERVICE-D04:PROG.
- **Next stop: MON 44B GetUserEntry with the shortened name "ND-OPERATION'"** (call #5804 in
  monlog/DS-XCOM-A06-20261227-062521-T1-2.LOG; in A=000330 D=000037 T=0 X=000374 L=004001 B=000627):
  "stopped: GetUserEntry (44B): a shortened user name that fits one user".
- Lane 2 (b389-emulator.err line 15977, the same registers, the same call 5 times): `[GRET 44B] skip A=000330`, so
  real SINTRAN takes "ND-OPERATION" as the one user it fits (the test root has user ND-OPERATIONS). The words real
  writes into the user entry are not in the trace [OPEN]. 44B is below 200B: MON lane low.

## NOTIS-DS D04 on sintranx m30 against boot 389 (2026-12-27, run ~/notis-lane/sx/sds30)

m30 (md5 6f57a4d5, checked) carries M244. Same floppies and answers [V, transcript.bin].
- The 44B "ND-OPERATION'" stop is gone: DS-SUBSTITUTE:PROG is copied to (ND-OPERATIONS), and the rest of floppy 02D,
  the Norwegian language floppy, "writing the file DS-LOAD-D04:MODE" and "make NOTIS-DS ready for use" all match boot 389.
- **Next stop: inside `@MODE (NOTIS)DS-LOAD-D04:MODE,(NOTIS)DS-LOAD-D04:LIST`, at line 56-58 of that mode file**
  (`@(NOTIS)DS-SERVICE-D04`, then `SET-PAR LOGGING-LANGUAGE NO`, `SET-PAR DATABASE.DEFAULT-DIRECTORY-DATABASE `):
  DS-SERVICE-D04 call #345, **MON 213B GetDirUserIndexes** with the text "SET-PAR:@DA'" (in A=000047 D=000001 T=006061
  X=006061 B=006245, return to 130531B): "stopped: ... the character 100 (not measured)"
  (monlog/DS-SERVICE-D04-20261227-074640-T1-5.LOG).
- The [STOP] printed on screen is the next one, 321B UEAdministrator function 7 in the following program ("after a
  program that ended neither by 0B, 65B nor a user break"); it follows from the 213B stop.
- Real (boot 389) runs the mode file to "* The installation of NOTIS-DS for ND-500 version D04 completed. *". No 213B
  at P=130530 is in b389-emulator.err (the only 213B there is at P=073366), so the lane-2 answer to this call is not in
  the trace [OPEN]. 213B is 200B or more: MON lane high.

**Correction (2026-12-27): the m29 and m30 DS D04 runs (sds21, sds30) and the earlier m27 run (sds1) used the wrong
user reservations.** Their roots are copies of ~/sintranx-test/root, where NOTIS-DS has pages_reserved 0 and NOTIS 0
(15 of its 33 users have 0 reserved; its USERS.JSON comment: "sintranx test root (SYSTEM, GUEST, RONNY)"). The installer
then gave NOTIS 8136 pages itself ("Giving PACK-ONE:NOTIS 8136 pages"). Boot 389 started from wp1w-ds (md5 b5eeb338),
where `ndtool -u` gives NOTIS-DS 400 reserved / 1 used and NOTIS 9400 / 8188 [V]. With 0 reserved, USER-STATISTICS gives
"0 PAGES USED OUT OF 0 PAGES" for NOTIS-DS, DS-XCOM leaves the default directory empty, the mode file gets
"SET-PAR DATABASE.DEFAULT-DIRECTORY-DATABASE" with no value, and DS-SERVICE reads the next mode lines as answers (MON
lane high's trace). So the 213B "SET-PAR:@DA'" stop of sds30 is a set-up difference, not a MON-call defect.

## A sintranx root made from the wp1w-ds pack (2026-12-27, ~/notis-lane/sx/rwp1w/root)

Made by the NOTIS lane's own script ~/notis-lane/tools/pack2root.sh (in no repository; the coordinator queues for Ronny
whether such a converter should become a sintranx tool) [V]:
- source pack: ~/notis-lane/base/wp1w-ds.img, md5 b5eeb338e2f78058c6b72b5260a5a67f, the start pack of boot 389;
- files: `ndtool -x --xat -d` (never -p), 302 files in 8 user folders;
- USERS.JSON: first built from `ndtool -u` alone (slot, reserved, used). That root failed at once: 44B stopped with
  "ndfs.enter_count of user SYSTEM is not there" (run sds31, first try). So USERS.JSON is now written by
  ~/notis-lane/tools/users.py from the pack's own 64-byte user entries, read with norskdata-ndfs (ndfs-py): enter
  count (byte 1), password (18-19, only when not 0), date created (20-23), last entered (24-27), reserved and used,
  directory and user index, default file access (40-41) and the eight friend words (48-63) as `NAME=LETTERS`; nothing
  else. NOTIS-DS: slot 13B, 400 reserved / 1 used; NOTIS 12B, 9400 / 8188; SYSTEM and RT have enter count 1, as the
  users-json page says of the lane-2 pack. The friend decoding gives USER-ENVIRONMENT "SYSTEM=RWAD,RT=RWAD", the same
  text as the test root's entry. Bytes 38-39 and 46-47 are 0 in all 12 entries. Object blocks are then given by sintranx
  src/tools/root_users.py; users with no files get an empty folder;
- **taken from a copy of the test root, not from the pack:** DEVICES.JSON, SINTRANX/ (settings), SEGMENTS/ and
  SEGMENTS.JSON. **The segments therefore come from the test root, not from the pack's SEGFIL files**, so which
  reentrant subsystems and segments exist differs from boot 389 (the pack's SEGFIL0-2 files are in SYSTEM as plain
  files only). This may matter to the DS load step.

## NOTIS-DS D04 on sintranx m30 from the wp1w-ds root (2026-12-27, run ~/notis-lane/sx/sds31)

Root: ~/notis-lane/sx/rwp1w/root (above). Same floppies and answers as boot 389 [V, transcript.bin].
- The check: `USER-STATISTICS NOTIS-DS,TERMINAL` gives "1 PAGES USED OUT OF 400 PAGES" and NOTIS "8188 PAGES USED OUT
  OF 9400 PAGES", as `ndtool -u` gives for the pack.
- **The install runs to the end**, as on boot 389: "* The installation of NOTIS-DS for ND-500 version D04 completed. *",
  then the LOAD-MODE lines and "Delete the file (SYSTEM)DS-INSTALL:XCOM". The "Illegal user name / ^ENTER
  'ND-OPERATION'" lines after floppy 02D are on both sides (b389 transcript line 118): the pack has no user
  ND-OPERATIONS.
- First difference after the install, in the checks typed afterwards: `FILE-STATISTICS (SYSTEM)DS-SERVICE-D04:PROG`
  gives "not done: the pages of an indexed file are not kept" on sintranx; boot 389 prints the file's statistics
  (transcript line 234). That file came into the root from the pack with ndtool (an indexed file); the copy the
  installer wrote, (NOTIS)DS-SERVICE-D04:PROG, gives its statistics on sintranx. Not yet compared field by field [OPEN].
- So the 213B stop of sds30 is confirmed as the set-up difference: with the pack's reservations it does not happen.

## The FILE-STATISTICS difference after the DS D04 install, and NOTIS-TF on m30 (2026-12-27)

**FILE-STATISTICS (SYSTEM)DS-SERVICE-D04:PROG** [V]: that file is not from the pack. The installer makes it with
COPY-FILE from (NOTIS)DS-SERVICE-D04:PROG (sds31 run.log line 14347). The .xat COPY-FILE wrote has no
ndfs.pages_in_file, bytes_in_file or holes (only rights, owner, dates, file_type_flags 8 = indexed, open count), so
ndmonlib prints "not done: the pages of an indexed file are not kept" (mon_file_table.c line 6256). The source's .xat
has pages_in_file 84; the data bytes are the same (cmp). Real prints "84 PAGES , 172032 BYTES IN FILE" for the copy
(b389 transcript lines 234-243). So the missing field is the page count of a file made by COPY-FILE, in ndmonlib;
there is no ndtool part. Sent to MON lane low.

**NOTIS-TF N09 on m30, root = the root left by sds31** (run ~/notis-lane/sx/stf2) [V]: "(NOTIS)TF-MAIN-N09" prints
"Failed to read Conversation Language from User Environment", "NOTIS-TF version N09 ND-210079  1988-12-06" and waits at
"Drawer name:"; ESC gives "USER BREAK AT 2176B". No stop. The program and NOTIS-NTX-WP:INIT come from the pack. The
only lane-2 TF record (boot 217, base8) stopped before the banner on "AMBIGUOUS FILE NAME" (base8 has two
UE-ERMSG-EN-C files; this root has one, C06), so it is not the same set-up. A lane-2 row on boot 389's pack is written:
tools/image/lane2-commands/NOTIS-TF1.cmds.
- **Checked on m31** (md5 da072f1b, ndmonlib 80ab8f2 with M246; run ~/notis-lane/sx/sds32, the same root and input as
  sds31) [V]: the install completes again, and FILE-STATISTICS (SYSTEM)DS-SERVICE-D04:PROG gives "84 PAGES , 172032
  BYTES IN FILE", as boot 389. The access lines and "OPENED 1 TIME" are the same as boot 389's. The file number (109
  against 113) and the dates differ, as the clocks and the packs' file order do.

## Three lane-2-complete installs on m31, from roots made from their lane-2 start packs (2026-12-27)

m31 md5 da072f1b. Each root made by ~/notis-lane/tools/pack2root.sh from the pack the lane-2 run started from [V]:
- **INSTALL-DS-C C02** (run ~/notis-lane/sx/sdc3, root from wp1w md5 5f3ed632, against l2/ndsv9): stops after "Please
  wait ... checking for space on the segment files"; the mode job's TEMP file ends `*DUMP-SEGFILE-BITMAP,,,,` /
  "RT-LOADER: the command DUMP-SEGFILE-BITMAP is not built" / "*** BATCH JOB ABORTED ***". ndsv9 prints "Segment files
  OK!". Waits on Q70 (M220, MON lane low). No files written by the install to compare.
- **IN-DS-ID-EN-A00** (run sia3, root from wp1w-ds md5 b5eeb338, against l2/nida5): "The subsystem BACKUP-SYSTEM is not
  found.", where nida5 prints "Subsystem BACKUP-SYSTEM exist.". The reentrant subsystems of this root come from the
  test root's SEGMENTS (pack2root.sh takes SEGMENTS from a copy of the test root, not from the pack), and the test
  root has no BACKUP-SYSTEM. So this is the segments set-up difference written above, not a MON call. Past it, the
  DUMP-SEGFILE-BITMAP check (Q70) is next, as in sia2.
- **NOTIS-RP C02** (run srp3, root from app-wp1u md5 149ab2db, floppy 211065C02-EN-01D md5 4c149ba1, against
  l2/nirpchk): the plain `INST-RP-100-C02` typed at @ (as nirpchk typed it) gives `"INST-RP-100-C02"` / "NO SUCH FILE
  NAME" on sintranx. On lane 2 the same line starts the installer from the entered floppy: the file is only on the
  floppy, (FLOPPY-USER)INST-RP-100-C02:PROG (ndtool -t; app-wp1u has no INST-RP file). So real SINTRAN's lookup of a
  program name typed at @ also finds a file of FLOPPY-USER on an entered directory while logged in as SYSTEM. Which
  rule does that is NOT VALIDATED (not carved). This is the command processor's program lookup (ndmonlib
  mon_command_program), not a MON call.

## DRAW0-B04, BG-UI0-EN-C04 on m31, and boots 504 and 509 (2026-12-27)

- **BG-UI0-EN-C04** (run ~/notis-lane/sx/sdg3, root = the root left by sdi1): "Cannot find the BG-PRINTERS file on your
  user or on user SYSTEM", then the menu "BG: Create  Work-area  Archive  Services". SAME as boot 282.
- **DRAW0-B04** (run ~/notis-lane/sx/sdg2, same root): **differs by terminal (Q141), not a sintranx defect.** Calls
  #51-#82 match boot 282. At #83, MON 66B on terminal 1, real answers A=0 and polls until ESC gives "SORRY! THIS IS NOT
  A TERMINAL WITH A GRAPHIC OPTION"; sintranx answers A=76B and reads the text with MON 1B, then draws the DRAW menu.
  The core lane found the 62 bytes are the TDV graphics board's identity text ("TD720 FW067 V1.4 ...") sent by the
  terminal emulation sintranx carries, as the answer to DRAW's ESC " 17 h; lane 2's terminal sends nothing. Question
  Q141 is for Ronny.
- **Boot 504 (NOTIS-RE1, a copy of wp1w-ds):** `LIST-REENTRANT BACKUP-SYSTEM` lists one line, `0B 1B 130B
  BACKUP-SYSTEM-I` (b504 transcript line 80); the full list has BACKUP-SYSTEM-I and DS-BACKUP-EN-C02. So the name
  IN-DS-ID-EN-A00 asks for is matched by its shortened form, and the sia3 root lacks the BACKUP-SYSTEM-I entry because
  its SEGMENTS came from the test root.
- **Boot 509 (NOTIS-RP2, nirpchk's three lines on app-wp1u):** `INST-RP-100-C02` gives `"INST-RP-100-C02"` / NO SUCH
  FILE NAME, the same as boot 508 and as sintranx srp3. So the two cut-off commands of b508 are not the cause, and
  nirpchk's start is still unexplained [OPEN]; the next thing to compare is how the floppy was attached at boot.
- **Boot 513 (NOTIS-ENC1, INST-ENCRYPT-A01 on app-wp1u):** real prints "ERROR 24 AT  24443; PRIVILEGED INSTRUCTION",
  then "ERROR * 15B:44B ... BAK01.24443B / SINTRAN III Runtime System / Privileged instruction", the same as sintranx
  senc1. The program's MON 312B for 322B answers skip with A=041424B on both sides (b513 emulator.err line 10717). So
  the stop is SAME; with this set-up the encryption installer does not run on real SINTRAN either. Why it runs a
  privileged instruction (for example a ring or user it needs) is NOT VALIDATED.
- **Correction:** segment 130B is on the wp1w-ds pack (`ndtool --segments`, octal numbers: 130, no name, 120 pages,
  segment file 0). The earlier "no BACKUP segment" read dropped every unnamed row.
- **IN-DS-ID-EN-A00 on m31 with real's reentrant list (run ~/notis-lane/sx/sia4)** [V]: private root
  ~/notis-lane/sx/rwp1wds-re/root = rwp1wds with SEGMENTS.JSON "reentrant" replaced by the 12 lines of boot 504's
  LIST-REENTRANT (BACKUP-SYSTEM-I 0B/1B/130B ... DS-BACKUP-EN-C02 0B/1B/163B; the two ND-500 standard domains are not
  in that list; the "segments" part is the test root's). Module 3 now prints "The computer's SINTRAN version is ok.",
  "Subsystem BACKUP-SYSTEM exist.", "User SYSTEM has enough free pages.", "User NOTIS has enough free pages.", the same
  as l2/nida5. **Next stop:** the program writes (SYSTEM)X-COM-001:MODE (`@DISABLE-ESCAPE-FUNCTION,,` / `@RT-LOADER` /
  `DUMP-SEGFIL-BITMAP,,,` / `EXIT`) and runs it with MON 70B CallCommand (#1245, `MODE (SYSTEM)X-COM-001:MODE,
  (SYSTEM)TEMP-FILE-1D:TEMP`), then ends by MON 0B. The TEMP file holds "RT-LOADER: the command DUMP-SEGFILE-BITMAP is
  not built." and "*** BATCH JOB ABORTED ***"; nothing more is printed and the menu does not come back. nida5 goes on to
  "There is enough continous pages free on SEGFILE." So it waits on Q70 (DUMP-SEGFILE-BITMAP), the same stop as DS C02
  (sdc3).

## Q70 facts: what DUMP-SEGFILE-BITMAP prints on real SINTRAN and how IN-DS-ID-EN-A00 reads it (2026-12-27)

Research only; nothing built. Q70 is in test-system-layout-2026-12-13.md ("what should RT-LOADER's DUMP-SEGFILE-BITMAP
print on sintranx?", options a, b, c).

**What real prints** (no new row needed; lane-2 records already hold it) [V]: the short form inside RT-LOADER,
`DUMP-SEGFIL-BITMAP,,,`, lane-2 boot 77 (WSL `~/mlow-keep/b77-session.log` lines 133-237): per file `SEGMENT FILE NO:  n`,
the in-use bitmap rows, then three lines

```
NUMBER OF PAGES IN SEGMENT FILE:  23420
FREE PAGES ON SEGMENT FILE:         336
NUMBER OF CONTINUOUS FREE PAGES:    277
```

for file 0; file 1 764/764/764; file 2 1750/1750/1750 (all octal); then `SEGMENT FILE NO.   3 NOT DEFINED`. The long form
`DUMP-SEGFILE-BITMAP,,,,` prints the same layout (run l2/nrg3, transcript lines 65-160).

**How the ID installer reads it** [V, read from the installer's own mode text on floppy 211093A00-EN-01D,
`(FLOPPY-USER)IN-DS-ID-EN-A00:PROG` lines 3825-3889 and `:INIT` lines 192-195, taken out with `ndtool -x --xat` from a
copy of the floppy (md5 checked)]:
- `:INIT`: `^seg_cont_need == 515` ("number of continuous pages on the segment file needed") and `^need_free_seg == 6`.
- `check_segment`: it writes `@DISABLE-ESCAPE-FUNCTION,,` / `@RT-LOADER` / `DUMP-SEGFIL-BITMAP,,,` / `EXIT` as a mode
  job with output to `(<_user>)TEMP-FILE-<_terminalnumber>:TEMP`, runs it, then reads that file line by line.
  - It skips every line without the text `NUMBER OF CONTINUOUS`.
  - On such a line it takes the text from the first digit on (`_find(xbuffer,'^d')`), reads it as an OCTAL number
    (`^octal` / `^oct_no = <fr_str>` / `^decimal`), and compares it with 515 (decimal).
  - The first segment file with at least 515 continuous free pages makes it pass ("There is enough continous pages free
    on SEGFILE.", message 311). If none has, it prints message 315 "The segfile has NOT enough continuous pages free."
    and stops the install.
  - Nothing else in the output is read: not the bitmap rows, not the page totals, not the NOT DEFINED line.
  - On boot 77's pack: file 0 has 277B = 191 (too few), file 1 764B = 500 (too few), file 2 1750B = 1000 (enough).
- `check_free_seg` (the next step): RT-LOADER `LIST-FREE-SEGMENT,,` to the same TEMP file; it counts the numbers on the
  lines (each found after a space, `_find(xbuffer,' ^d')`) and needs 6 (`need_free_seg`); message 323 "There is enough
  free segments." or 322 "There is NOT enough free segments.".

**What this means for Q70's options (from the text above, not run):**
- (b) as written (file 0 sized to sintranx's own RT-loader pages, files 1-3 NOT DEFINED) passes only if file 0 then shows
  515 or more continuous free pages; with file 0 "sized to the pages given out" it would show few or none, and ID stops
  with message 315. So (b) unblocks ID only if the file it prints has at least 515 (1003B) continuous free pages.
- (a) (lane 2's sizes) passes: file 2 has 1000.
- The DS C02 and RG installers read the same output from compiled programs (DS-XCOM, INST-RG-100-C02:PROG); their
  reading rule is not in plain text and is NOT VALIDATED. DS printed "This system requires 1114 pages on the segment
  files." (see Q70's own text).

## ID's second RT-LOADER job, LIST-FREE-SEGMENTS: what it needs and whether it is buildable (2026-12-27)

**How the ID installer reads it** [V, `(FLOPPY-USER)IN-DS-ID-EN-A00:PROG` lines 3891-3953 on floppy 211093A00-EN-01D]:
`check_free_seg` runs only if `need_free_seg` (6, `:INIT` line 195) is not 0. It writes `@DISABLE-ESCAPE-FUNCTION,,` /
`@RT-LOADER` / `LIST-FREE-SEGMENT,,` / `EXIT` as a mode job with output to its TEMP file, then reads the file line by
line. On each line it repeatedly finds `' ^d'` (a space then a digit), counts one, and goes on after it
(`xbuffer:=xbuffer(fsn+2:)`). At 6 it passes ("There is enough free segments.", message 323); at end of file with fewer it
prints message 322 "There is NOT enough free segments." and stops. It does not read the values, so their size and order
do not matter to it; only that at least 6 numbers each follow a space (other text with a space before a digit would
count too).

**What lane 2 prints** (reentrant-segments-2026-12-04.md section 2): "free segments in octal, 8 a line: `32 33 34 132 133
134 135 ...` to `3261`"; after three LOAD/DUMP-REENTRANT commands 132B-134B are gone. Only that summary is kept: no raw
screen or file of it exists in the records searched (~/mlow-keep, ~/notis-lane, ~/app-l2, new-planc docs).

**What sintranx's SEGMENTS.JSON gives:** the "segments" list (number, name, file, pages) of the segments sintranx itself
holds, and the reentrant list. It has no SINTRAN segments (real's 1-127B), and no rule for the top of the range.

**Buildable from measured facts alone? No, not as real prints it.** Not measured: the exact spacing and line layout;
which numbers count as free (why 32B-34B are listed while SINTRAN segments around them are not: ndmonlib BUGS M64); where
the list ends (3261B on that pack) and why. What IS measured is enough for the ID installer's own test (6 numbers after
spaces), but a list built to pass that test without the real rule would be an answer made to fit, so no test cases are
written yet.

**Lane-2 row to measure it:** `tools/image/lane2-commands/NOTIS-LFS1.cmds` on a copy of wp1w-ds: LIST-FREE-SEGMENTS to
a file (bytes kept with ndtool -x --xat), the same to TERMINAL, and the installer's `LIST-FREE-SEGMENT,,` form; plus
`ndtool --segments` of the pack after the run, to match each listed number against the segment table. Test cases for
MON lane low follow from that boot: input = the segment table of that pack, expected = that file's bytes.

## Q125 facts: LOOK-AT in BACKUP-SYSTEM I05's load mode file (2026-12-27)

Research only; nothing built. Q125 (test-system-layout-2026-12-13.md): may ndmonlib give sintranx a second dialogue,
for LOOK-AT? Options (A) build the SEGMENT form as a dialogue like RT-LOADER's, (B) leave it stopping by name.

**What real prints** (no new row needed): boot 244's output file (SYSTEM)BACKUP-LOAD-I:OUT, already in
look-at-carve-2026-12-26.md: `@LOOK-AT SEGMENT DMASEG` / `READY:` / `10/ 000000 1` / ` 000503 .` / `-END`. The carve of
L07 LOOKA (112134B) is on the same page.

**What the mode file feeds it** [V, (SYSTEM)BACKUP-LOAD-I:MODE as the installer wrote it, sintranx run sbs1 root]: only
"MODIFICATION PATCH 2" is active: `@LOOK-AT SEGMENT DMASEG`, `10/1`, `.` ("enables the DMA-Server to allocate its
buffers in the lower part of memory"). PATCH 1 (`132337/0`) is commented out with @CC. LOOK-AT is the file's last
command; only @CC lines follow it.

**What the installer reads from it: nothing seen.** The installer (INST-BASY-I05:PROG, compiled, so its text cannot be
read as XCOM) works like this on both sides [V, sbs1 MON logs INST-BASY-I05-*-T1-1, INST-BASY-I-*-T1-2, -T1-3; boot 244
transcript]: it writes the mode file (MON 120B), sets termination handling (MON 206B), runs
`@MODE (SYSTEM)BACKUP-LOAD-I:MODE "BACKUP-LOAD-I:OUT"` with MON 70B, and ends with MON 0B; the termination handling
starts it again afterwards. On real, the next start prints "--> Directory 210337I05-XX-01D released.", "Remove floppy
... and type CR", the termination-handling note, "Press RETURN to continue.", the two IMPORTANT boxes and "<< Installation
finished >>". None of that names the mode job's result, and the installer's MON calls after the 70B are 0B only, so
there is no sign it opens BACKUP-LOAD-I:OUT (whether a later start reads it is NOT VALIDATED: the program text is
compiled and no third start happens on sintranx).

**So what Q125 decides:** whether LOOK-AT runs through. On sintranx the mode job aborts at the LOOK-AT line
("LOOK-AT: not done ... (question Q125)", then `10/1` gives ILLEGAL COMMAND and "BATCH JOB ABORTED"), and the installer's
final start (the "released ... Installation finished" part) never comes. What LOOK-AT must do for this install, from
the measured record: accept `SEGMENT <name>` for an RT-loader segment, print READY:, take `10/`, print the word at 10
(000000), take `1` + RETURN, store 1, print the next word (000503), take `.`, save the segment, print -END. The bytes
it writes go into DMASEG (word 10 := 1), which matters only when the DMA server runs, not to the installer.

## Q67 facts: MON 244B and 245B for the entered UE floppy (2026-12-27)

Research only; nothing built. Q67 (test-system-layout-2026-12-13.md, restated 26 Dec): may sintranx give the UE C03
installer the real description of a floppy it has entered? Spec: q67-device-table-spec-2026-12-26.md. Evidence: ndmonlib
BUGS M207 (244B), M209 (245B).

**The 21 words real gives at 244B** (ndmonlib BUGS M207; probe APPGB, ~/app-keep/gdir; boot 4 the same layout), for
T 050B with 210518C03-SW-01D entered on FLOPPY-DISC-1 unit 0: skip, A 3, words
`100000 001145 022001 002620 117732`, the name `210518C03-SW-01D` in words 5-12, then
`040000 001146 040000 000776 000000 000462 000000 000001`.

**Which of them the floppy holds** [V, read here]: bytes 2016-2047 of the first page of floppy 210518C03-SW-01D (archive
image ND-disk-00178.img.gz, md5 a1fe302fe2d656c4cc367fca0d72c6d8, checked; the second image ND-disk-00049,
a218277b..., holds the same bytes) are `031061 030065 030470 041460 031455 051527 026460 030504` ("210518C03-SW-01D")
`040000 001146 040000 000776 000000 000462 000000 000001`: exactly words 5-20 of real's answer. The bytes before
(2006-2015) are filler 040100B. So 16 of the 21 come from the image.

**Which come from SINTRAN itself** (M207, the ND-500 lane's live reads, nd500-registers-2026-12-23.md sections 27-30; not
re-run by this lane):
- word 0 `100000`: a running word written at ENTER (COLDE stores 0, 140721B sets bits; TER20 counts the low 10 bits while
  files are used). Bits 15, 14, 12: how they get set is not read.
- word 1 `001145`: the device-name entry's word 16B (001145B) + unit * 10000B (unit 0).
- word 2 `022001`: low byte = the name index (1, FLOPPY-DISC-1); high byte 022B not explained.
- word 3 `002620`: directory index * 2 + 2500B (index 50B).
- word 4 `117732`: ENNNT (177623B) by unit: unit 0 117732B, unit 1 117735B (SX1D, SX2D in SYMBOL-2-LIST).
- A 3: from the device-name entry's word 13B (020401B: 3 when bits 10 and 6 are 0).

**What 245B gives** (M209, probe MHNE, floppy 00178 on FLOPPY-DISC-1 unit 0): name index 1, skip, 14 words
`043114 047520 050131 026504 044523 041455 030447 000000` (FLOPPY-DISC-1'), `000000`, `000232` (capacity, not the image
size), `000400`, `020401`, `030656`, `001146`; all SINTRAN's device-name table (segment 101-S3DNAM word 2352B as stored;
at run time copied from the array at 127510B, filled while the system runs).

**The dump at the 245B call of the real UE install (MLB169D rerun, P=074120):** asked MON lane low whether it has run;
not found in ~/mlow-keep or among the committed rows (only MLB169D.cmds itself, commit 68d63c518). [OPEN until answered]

**Still unmeasured:**
- the 21 words and 245B's words in the UE installer's own run (boot 248 shows only the skip and A=3 at 244B, A=X=667B
  T=50B B=1141B); what is above is from the probes APPGB and MHNE on the same floppy, which is expected to give the same
  but is not the installer's own record;
- the meaning of 244B word 0's bits 15/14/12 and word 2's high byte 022B; whether they change between boots;
- device-name words 11B, 12B, 14B, 15B (capacity 232B, 400B, 030656B, 001146B): only their values, not what sets them;
- whether segment 101-S3DNAM's stored entry equals the live one in every word;
- FLOPPY-DISC-2 and DISC-SCSI-1 records (no measurement).
- **The installer's own 244B record, from boot 263** (MON lane low: MLB169D again with ND100X_GUEST_MON_DUMP=245@74120,
  same set-up as boot 248; WSL ~/mlow-keep/b263-dump245.txt, 262144 bytes, md5 f6026b4988a3e428626cd72b291bba99) [V,
  decoded here]: the dump file is 64K words of I space then 64K words of D space, big-endian (nd100x
  src/cpu/cpu_guest_mon_debug.c, cpu_guest_mon_dump_at), taken at the first 245B from P=074120 before it is answered
  (b263-emulator.err line 49503; the 244B just before, line 49501-49502: A=X=667B D=27B T=50B B=1141B, skip, A=3). D space
  at 667B holds `100000 001145 022001 002620 117732 031061 030065 030470 041460 031455 051527 026460 030504 040000 001146
  040000 000776 000000 000462 000000 000001`: the same 21 words as probe APPGB, in the installer's own run. So the first
  "still unmeasured" item above is closed for 244B. 245B's answer (14 words into 651B, T=1) is NOT in this dump: it was
  taken before the call was answered; 651B then holds `000612 000000` and part of the floppy name. The 14 words of 245B in
  the installer's run are still unmeasured (a dump at the next call after 245B would give them; MHNE's probe values are
  the expected answer).
  The installer's next call after that 245B is 243B at P=074060 (b263-emulator.err line 67252, B=1141B, the second 243B
  from that P). So the same boot with `ND100X_GUEST_MON_DUMP=243@74060` and `ND100X_GUEST_MON_DUMP_NTH=2` would hold the
  245B answer at D 651B (14 words), unless the program changes 651B between the two calls (NOT VALIDATED).

## Q89 facts: user NOTIS and NOTIS-DS in the test files against the real NOTIS packs (2026-12-27)

Q89 (test-system-layout-2026-12-13.md, 25 Dec): should the test files' user list match the NOTIS pack? Read here [V]:
- **Test files now** (`~/sintranx-test/root/USERS.JSON`, last written 2026-12-23 21:59): NOTIS user index 15,
  `ndfs.pages_reserved` 0, `ndfs.pages_used` 7236; NOTIS-DS user index 16, reserved 0, used 0. Unchanged since Q89 was
  written.
- **Real packs, `ndtool -u`:**
  - wp1w.img (the pack before NOTIS-DS; the DS C02 install's start pack, md5 5f3ed632): 11 users, NOTIS 101 files, 9400
    reserved, 7339 used; no NOTIS-DS.
  - wp1w-ds.img (after DS C02, md5 b5eeb338; the start pack of DS D04 boot 389 and of ID nida5): 12 users, NOTIS 114
    files, 9400 / 8188; NOTIS-DS [013] 6 files, 400 / 1. So NOTIS-DS is made by the DS C02 install, with 400 pages.
  - The full user list of wp1w-ds (index, files, reserved/used): SYSTEM 105 24750/19136, FLOPPY-USER 0 0/0, UTILITY 3
    1002/184, BPUN-FILES 0 0/0, SCRATCH 40 2500/87, RT 0 0/0, DOMAIN-USER 1 2000/168, RONNY 1 500/5, TEST 0 200/0,
    USER-ENVIRONMENT 32 1230/1052, NOTIS 114 9400/8188, NOTIS-DS 6 400/1.
  So real's NOTIS pack user list is recorded (here, and in the roots ~/notis-lane/sx/rwp1w*/root made from those packs).
- **The core lane's root fix** (the plan's "Next" line: "the root's reserved pages are fixed after it (round 76)"): not
  done yet, and its rule is not written on the plan page that I found. It is about users whose files need more pages
  than they reserve; NOTIS (0 reserved, 7236 used) is one of them, so the fix would give NOTIS some reserved pages. It
  does not take NOTIS-DS out. So it changes Q89's option (b) part (NOTIS's pages) only if its rule gives 9400; option (a)'s
  NOTIS-DS removal stays a separate choice. NOT VALIDATED until the fix is written.
- The NOTIS lane's own runs no longer depend on Q89: they use roots made from the real packs (pack2root), which carry
  real's users and reservations.

## Q101 is the same case as Q67 (2026-12-27)

INST-RG-100-C02's 244B/245B against UE-INSTALL-C's [V, read here]:

| | UE C03 (boot 263, Q67) | RG C02 (lane 2 nrg1 and nrg3; sintranx srg1, srg15) |
|---|---|---|
| Floppy | 210518C03-SW-01D on FLOPPY-DISC-1 unit 0, directory 50B | 210193C02-EN-01D (md5 fb0926f2, checked) on FLOPPY-DISC-1 unit 0, directory 50B |
| 243B before | from P=074060, B=1141B | from P=074056, A=47B D=6B T=X=755B B=1141B; real: skip, A=1, T=50B |
| 244B | P=074102, A=X=667B D=27B T=50B B=1141B; real skip, A=3 | P=074100, the same A, X, D, T, B; real skip, A=3 (nrg1 emulator.err 11565, nrg3 72960) |
| 245B | P=074120, A=X=651B D=15B T=1 B=1141B; real skip, A=651B | P=074116, the same registers; real skip, A=651B (nrg1 11567, nrg3 72962) |
| sintranx | stops at 244B by name | stops at 244B by name: "directory 50B (210193C02-EN-01D on FLOPPY-DISC-1 unit 0): the host gives no directory record for an entered directory" (srg1 call #406) |

The two installers call the same library routine (P two words apart, the same registers and buffers), on the same
device, unit and directory index; only the floppy differs.

**The words real gives for RG's floppy:** MON lane low's boot 4 (ndmonlib BUGS M207: probe MONRJ with the registers
INST-RG-100-C02 uses, 210193C02-EN-01D entered on FLOPPY-DISC-1 unit 0, DIR INDEX 40): skip, A 3,
`100000 001145 022001 002620 117732`, the name, `040000 000774 040000 000776 000000 000462 000000 000001`. Words 5-20 are
the floppy's own bytes 2016-2047, checked here on the RG floppy copy: `031061 030061 034463 041460 031055 042516 026460
030504` ("210193C02-EN-01D") `040000 000774 040000 000776 000000 000462 000000 000001`. Words 0-4 are the same as UE's
(same device, unit, index). The installer's own 244B words in nrg1/nrg3 are not dumped (those runs had no dump); boot 4's
probe is the measurement.

**So Q67's answer covers RG too:** the same call, device, unit and directory; the 16 disc words come from RG's floppy
image, the other 5 and A from the same device-table record. Q101 can be folded into Q67.
- **Boot 526 (NOTIS-RP3, nothing put on the pack, MON trace on):** real still answers `"INST-RP-100-C02"` / NO SUCH FILE
  NAME after `ENTER-DIRECTORY,,FLOPPY-DISC-1,0` (b526 transcript), the same as 508 and 509. So the 0-byte MLAMACIMG:DATA
  was not the cause. The MON trace has no line with the name (the command processor's lookup is SINTRAN's own code, not a
  program's MON call; grep of b526-emulator.err for INST-RP finds nothing), so which names it tried is not in the trace.
  Left from the list: the nd100x build. nirpchk ran 2026-12-23 18:38; the nd100x commits before that time are 35fe7ed
  (16:15) and earlier, but which binary nirpchk used is not recorded (its driver script is gone) [OPEN]. Lane 2 is real
  SINTRAN on nd100x, so a build that changes this answer would be an nd100x difference (for example in the floppy
  controller), not a SINTRAN rule. nirpchk stays the only start and is not reproduced in three boots.
- **Boot 527 (NOTIS-LFS1) measured LIST-FREE-SEGMENTS** (MON lane low's report, the file checked here [V]):
  `~/mlow-keep/b527-out/LFS1-OUT.TEMP`, 6470 bytes, md5 dcda34c13aca21843dc5e7081332b273, no byte with bit 7 set. It is
  CR LF, then 892 octal numbers (no B), each right-aligned in 7 columns, 8 to a line (each full line 56 characters), every
  line ending CR LF, the last line short (4 numbers: `3256 3257 3260 3261`), nothing after it. The numbers: 32, 33, 34,
  then 164 to 376, then 1704 to 3261. To TERMINAL it prints the same; `LIST-FREE-SEGMENT,,` inside RT-LOADER prints the same
  to the terminal with no OUTPUT FILE: question; the quoted file name was taken at OUTPUT FILE: (both of the row's guesses
  held). Against `ndtool --segments` after the run (b527-segments.txt, MON lane low's reading, not re-read here): 001-032
  and 035-163 are defined, the last is 163; 33, 34 and 164-376 have no segment; 32 is listed although segment 032 exists
  (S3RTACC, in memory; ndmonlib BUGS M64). Not explained: why 377-1703 are left out and why the list ends at 3261.
  **Buildable now?** The layout is measured byte for byte; the rule for which numbers are free is not (the 32 case, the
  377-1703 gap, the 3261 end). So the expected output for this one pack is a fact, but a general rule from SEGMENTS.JSON
  is not. For ID's own check (6 numbers after spaces) any of these pass. A test case that IS a measurement: input =
  wp1w-ds's segment table, expected = this file's 6470 bytes. Anything else needs the free rule carved or measured on a
  second pack.
- **Boot 520 (NOTIS-RE2, base8u md5 47111d9d, checked in b520-inputs):** LIST-REENTRANT lists the two ND-500 standard
  domains CAT-CAT5-B and NC-A, then `0B 1B 130B BACKUP-SYSTEM-I`, and nothing else [V, b520 transcript]. So boot 425's UE
  entries all came from its UE-LOAD mode file, and a base8u root's reentrant list is this one line (the standard domains
  are a separate list). With this, a root for boot 425's set-up can be made from records only: base8u by pack2root, its
  SEGMENTS.JSON reentrant list = that line, the 31 UE files from a copy of b248-pack by md5, the USER-ENVIRONMENT quota
  line, and the two test-root files of b425-inputs-md5.txt. Not built yet.

## Boot 425's steps on sintranx, root base8u + USER-ENVIRONMENT (run sue8, 2026-12-27)

Root `~/notis-lane/sx/rb8ue/root`, private to the NOTIS lane, made from records only:

- pack2root.sh of base8u.img (md5 47111d9d...), as MON lane low's boots used it;
- 31 USER-ENVIRONMENT files taken from a copy of the boot-248 pack ND5000.IMG (unzipped md5
  cd731e0d5af8a615f0f6f2c54e447e3e); every one matched its md5 in b425-inputs-md5.txt;
- 4 NOTIS files from the test root, md5 matched to the records: WP-MAIN-N09:PROG fba6e2d4,
  NCALC-DMP-SW-D03:MODE bdd7c203, NCALC-S1-SW-D03:PROG 68bc07e7, NCALC-S2-SW-D03:PROG 3fecefee;
- (SYSTEM)NCALC-SW-D03:NDPF from the test root (51200 bytes, md5 0372ccf2ac712b8ed2a7df9853304838;
  the records give no md5, only its size, 25 pages, which matches);
- SEGMENTS.JSON reentrant list = BACKUP-SYSTEM-I on segment 130B only (as boot 520 read it);
- USERS.JSON page counts from b425-files-before and b425-files-diff (USER-ENVIRONMENT reserved
  2300, used 1978; NOTIS reserved 1000, used 503; SYSTEM used 17443).

Run on m31 (sintranx md5 da072f1b), as SYSTEM, the same commands as boot 425 (no LOGOUT between
steps, which boot 425 did have).

**First difference: `MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,`.**

- Real SINTRAN (boot 425, user SYSTEM): the mode file runs (`@cc Load and start the User
  Environment Profile Server.`, `@datcl`, `@unfix ueseg` ...).
- sintranx (user SYSTEM): `NOT READ ACCESS`. run.log line 283:
  `MON OPEN: '.../USER-ENVIRONMENT/UE-LOAD.MODE' access code 1, tier 00 -> 111B`.
- The file's access word (ndfs.access_bits in its .xat, from ndtool -x --xat) is 767 = 1377B:
  own RWACD, friend RWAD (no C), public none. USER-ENVIRONMENT has no friend list in
  USERS.JSON. ndmonlib (src/support/mon_file_rights.c, mon_rights_for_user) gives a user who is
  not the owner and not a friend the public tier, here 0, so SYSTEM is refused. On the real
  machine SYSTEM opened the same file. Whether real SINTRAN gives user SYSTEM read on every file
  or reads this word differently is NOT VALIDATED: boot 425 has no MON trace, so the real 50B
  open is not on record.
- Everything after it follows from it: no UE segments loaded, LIST-REENTRANT shows only
  BACKUP-SYSTEM-I; `(NOTIS)WP-MAIN-N09` answers `You must log in via USER-ENVIRONMENT` (real:
  `NO SUCH SEGMENT NAME`); NCALC-DMP mode loads NOTIS-CALC-SW-D03 on segment 176B (real: same
  name loaded); `NOTIS-CALC-SW-D03` answers `TOO LONG PARAMETER` (real: `UE-ERRORMESSAGES not
  available ... ERRCODE = 56B`). These later lines are not compared as differences, since the
  first one already changes the state.

To settle it: a lane-2 boot with the MON trace on, as SYSTEM, opening (USER-ENVIRONMENT)UE-LOAD:MODE
(or any file with public access none and SYSTEM not a friend), recording the 50B registers in and out.

### Q67: boot 528's dump at the second 243B (2026-12-27)

Dump ~/mlow-keep/b528-dump243.bin (row MLB169D, taken at the 2nd 243B from P=074060, before it was answered).
The call order in ~/mlow-keep/b528-emulator.err is 243B, 244B, 245B three times (lines 49791-49795,
67574-67578, 79248-79252). So the 2nd 243B is not the call right after the first 245B: between line 49795
and 67574 there are many other calls (66B from P=103361, 117B ...). The call right after the first 245B is
66B at P=103361 (line 49797). (My earlier note that the next call after 245B is 243B was wrong.)

D 651B to 664B in the dump: `000612 000000` and then twelve `020040` (spaces). That is the same as the
b263 dump taken before 245B, and not MHNE's 14 words (`043114 047520 ... 030656 001146`). So 651B was
written again by the program between the first 245B and the 2nd 243B, or 245B's answer never stayed
there. Which one, NOT VALIDATED. The installer's 245B answer is still unmeasured. A dump at the 66B call
at P=103361 just after the first 245B (line 49797) would give it; that needs the right
ND100X_GUEST_MON_DUMP_NTH for 66B@103361, counted from the trace.

### sue9: UE-LOAD:MODE with public read, as on boot 425's pack (2026-12-27)

A copy of rb8ue/root (rb8pr) with one change: (USER-ENVIRONMENT)UE-LOAD:MODE's .xat access word 767 -> 1791 (public R
added). First written as a set-up probe; boot 539 (below) showed this is boot 425's own set-up: 425's files were put with
ndtool --put, which gives public R (0x04FF), while 767 came from the boot-248 pack's .xat.
sintranx m32 (md5 3805bfdf), same commands as sue8.

- The mode file now runs, and matches boot 425 line for line up to `*new-segment ueseg,,DM,,,`.
- **Next difference:** real `NEW SEGMENT NO:   132`; sintranx `NEW SEGMENT NO:   216`.
  - Part of this is my set-up: the rb8ue root's SEGMENTS.JSON came from the test root (pack2root copies
    it), so segments 132B to 212B are used there, while on base8u 132B was free. So 216 vs 132 is
    not, by itself, a sintranx difference.
  - Correction (from MON lane low, checked here in the root): 213B was NOT free. The root's
    SINTRANX/RT-LOADER.json (copied from the test root, like SEGMENTS.JSON) holds loader segments
    136-141 decimal = 210B-215B (DSDSSEG 210B, DSDDSEG 211B, ... for DSDS, DSBS, IDMS, IDTS), so NEW-SEGMENT
    giving 216 follows the rule. UESEG is kept in RT-LOADER.json by design, not in SEGMENTS.JSON.
  - The sintranx defect is the other way round: LOAD-REENTRANT-SEGMENT and DUMP-PROGRAM-REENTRANT
    (ndmonlib mon_segments.c) check only named segments, so UE-MENU-C got 213B on top of a loader segment.
    UE-FUNC-C also got 216B, the number NEW-SEGMENT gave UESEG (why, not yet read). MON lane low fixes it
    test-first.
  - write-segment then prints MASS ADDR. 701 (real 17763): follows from the different set-up.
- After that the reentrant loads all go through (UE-MENU-C .. UE-ME-C on 213B-222B; real 133B-142B),
  UEXPS is declared (100130B, PASSIVE). `(NOTIS)WP-MAIN-N09` still answers `You must log in via
  USER-ENVIRONMENT` (real: `NO SUCH SEGMENT NAME`), not compared further.

To compare segment numbers fairly, the root needs base8u's own segment set, which pack2root does not take
from the pack today.

## NOTIS parts that looped in round 74: which subsystem each belongs to (research, 2026-12-27)

These are parts of a product. Each product's load-mode file builds the parts into one or more subsystems
(DUMP-PROGRAM-REENTRANT gives the subsystem its name and loads its first part; LOAD-REENTRANT-SEGMENT
adds the other parts on their own named segments). What the user types at @ is the subsystem name, not
the part's file name. All mode files below were read as text (bit 7 taken off).

Sources:
- [WP] (NOTIS)WP-100-DUMP-N:MODE, md5 1ec73008..., generated 22-FEB-89;
- [BG] (NOTIS)BG-100-DUMP-C:MODE, md5 6cd5ba54..., generated 02-AUG-88;
- [DR] (NOTIS)DUMP-DRAW-B-100:MODE, md5 85257c03..., generated 02-AUG-88;
- [IR] (NOTIS)IR-100-DUMP-G:MODE, md5 5d695524..., generated 08-JUN-88;
  the four from the wp1w-ds root copy (~/notis-lane/sx/rwp1wds-re/root, made from the wp1w pack earlier in
  this page);
- [PG] (RELEASE-NTX)DUMP-PG-K01:XCOM, md5 82cda517..., on floppy 210260K02-XX-01D (archive md5
  d0d083a00468b1c55e8fac6690ea98e8, copy md5 checked);
- [SEG] the test root's SEGMENTS.JSON (copy in ~/notis-lane/sx/rb8ue/root): segment numbers there, and the
  only source found for OR.

| Part (round 74 row) | Subsystem the user types | Its segments (name, number in the test root) | Source |
|---|---|---|---|
| WP-EDITOR-N09, WP-CMD-N09, WP-IO-N09, WP-RES-N09, WP-SPOL-N09, TF-UTIL-N09 | NOTIS-WP (main part WP-MAIN-N0, segment WPMAINN 164B); also NOTIS-TF (TF-MAIN-N, TFMAINN 165B) and WP-PRINT (WP-PRINT-N, WPPRINN 155B) | WPEDITN 156B, WPCMDN 157B, WPRESN 160B, WPION 161B, WPSPOLN 162B, TFUTILN 163B, each by LOAD-REENTRANT-SEGMENT | [WP], [SEG] |
| DRAW1-B04, DRAW2-B04, DRAW3-B04 | NOTIS-DRAW-B (main part DRAW0-B, NDR0B 134B) | NDR1B 135B, NDR2B 136B, NDR3B 137B | [DR], [SEG] |
| BG-UI2-EN-C04 | NOTIS-BG (main part BG-UI0-EN-C, BGEN0C 140B) | BGEN1C 141B (BG-UI1), BGEN2C 142B (BG-UI2) | [BG], [SEG] |
| BG-PR1-EN-C04, BG-PR3-EN-C04 | BG-PROD-EN-C (main part BG-PR0-EN-C, PREN0C 143B); BG-RAST-C is a third subsystem (BGRASTC 147B) | PREN1C 144B (PR1), PREN2C 145B (PR2), PREN3C 146B (PR3) | [BG], [SEG] |
| IR-START/EDIT/SERO/DB-SW-G03 (IR-*) | NOTIS-IR-SW-G (main part IR-MAIN-SW-G, IRMASWG 172B) | IRSTSWG 166B, IREDSWG 167B, IRSESWG 170B, IRDBSWG 171B | [IR], [SEG] |
| IR-SERVICE/UPDATE/SPADOK-SW-G03 | each its own subsystem: IR-SERVICE-SW-G (IRSVSWG 173B), IR-UPDATE-SW-G (IRUPSWG 174B), IR-SPADOK-SW-G (IRSPSWG 175B) | one segment each | [IR], [SEG] |
| IR-MAIN-SW-G03 | it is the main part of NOTIS-IR-SW-G (above) | IRMASWG 172B | [IR], [SEG] |
| PG-JULIE-K66, PG-PAGINATE-K66 | PG-<language>, e.g. PG-EN (main part PG-MAIN-<language>, segment PGMAI<language>); BATCH-PG is a second subsystem (PG-BATCH-1/2/3, PGBATC1-3) | PGJULIE, PGPAGIN (also PGEDITO, PGUTILI), by LOAD-REENTRANT-SEGMENT; not in the test root's SEGMENTS.JSON | [PG] |
| OR-COMMAND-C00, OR-JULIE-C00 | NOT FOUND: no load procedure for OR on any catalogued floppy (210636C00-EN-1D and -XX-2D hold only programs and text files) nor in the wp1w root | test root has ORADCOM 207B (SYSTEM)OR-COMMAND-C, ORJULIE 204B (SYSTEM)OR-JULIE-C, ORMAIEN 201B (SYSTEM)OR-MAIN-EN-C, OREDITO 202B, ORUTILI 203B, ORADUTI 205B, ORADDIS 206B; who wrote those and the subsystem name: NOT VALIDATED | [SEG] |
| NOTIS-BG-SW-B02 | NOT FOUND: no load procedure in the archive catalogue or the wp1w root mentions it; BG-100-DUMP-C is for version C only | not in the test root's SEGMENTS.JSON | catalogue search, wp1w root |

Notes:
- The mode files name the parts short (WP-EDITOR-N, DRAW1-B, BG-PR1-EN-C, IR-MAIN-SW-G); the files on the pack
  are N09, B04, C04, G03. That SINTRAN takes the short name as the full file is the usual file-name
  abbreviation; that it picks exactly these versions when several are present: NOT VALIDATED.
- The test root holds all these segments but its reentrant list holds only BACKUP-SYSTEM-I: so no subsystem
  name above is known to the test root, which is why typing one cannot work there yet (MON lane low's finding).
- Each load-mode file is to be run as SYSTEM after the product's files are on the pack (header of each file:
  "Include the following command in the DUMP-REENTRANT file: @MODE (PACK-ONE:NOTIS)...:MODE,,,,,").
  PG's is a :XCOM command file and asks for a language (default EN) unless run as user RELEASE-NTX.

## RP4 result: boot 531 (2026-12-27)

Records WSL ~/mlow-keep/b531-* (row NOTIS-RP4; set-up in the row). Read in the transcript:
- ENTER-DIRECTORY,,FLOPPY-DISC-1,0 worked: `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 211065C02-EN-01D`.
- `LIST-FILES (211065C02-EN-01D:FLOPPY-USER),,` lists INST-RP-100-C02:PROG, RP-SETUP-C02:XCOM, NOTIS-RP0-EN-C02:PROG,
  NOTIS-RP1-EN-C02:PROG, UE-ERMSG-EN-B03:ERR.
- `LIST-FILES INST-RP,,` (no directory, no user) lists nothing; the plain `INST-RP-100-C02` gives `NO SUCH FILE NAME`.
- So on real SINTRAN as SYSTEM, a bare name does not reach FLOPPY-USER's files on the entered floppy. The earlier NO
  SUCH FILE NAME in 508, 509 and 526 is this, not a missing floppy. Why l2/nirpchk started the installer from the plain
  line is still not explained (its set-up differs; NOT VALIDATED which part).
- Next: row NOTIS-RP5 (tools/image/lane2-commands/NOTIS-RP5.cmds) starts it as
  `(211065C02-EN-01D:FLOPPY-USER)INST-RP-100-C02`, same set-up.

## RP5 result: boot 570 (2026-12-27)

Read in WSL ~/mlow-keep/b570-transcript.txt (inputs md5 149ab2db, 4c149ba1 as the row): started by its full name,
`(211065C02-EN-01D:FLOPPY-USER)INST-RP-100-C02` runs on real SINTRAN: "Installation of NOTIS-RP version C on ND-100
16-DEC-88", "Initializing WAIT approx. 60 seconds", "Before the installation please make sure that no one is using any
version of NOTIS-RP.", then `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >`. The row had no answer; ESCAPE gave
"You have typed ESCAPE, and the installation of RP is aborted", CLEANUP, "E N D", then `AMBIGUOUS SUBSYSTEM` at @
(which input that answers: NOT VALIDATED). Next row NOTIS-RP6 answers CONTINUE with RETURN and stops at the next question.

## RP6 result: boot 572 (2026-12-27)

Read in WSL ~/mlow-keep/b572-transcript.txt: the RETURN at `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >` brought
`Which language(s) should be installed (type ? for explanation). >`. No answer in the row; ESCAPE aborted as in 570
(CLEANUP, E N D, then AMBIGUOUS SUBSYSTEM at @). Next row NOTIS-RP7 types ? there to read the choices.

## RP7 result (boot 574) and the RP8 row (2026-12-27)

Boot 574 (WSL ~/mlow-keep/b574-transcript.txt, as reported by MON lane low): "?" at the language question printed the
twelve languages ENGLISH (EN) ... PORTUGUESE (PO), "may be abbreviated ... separated by commas", then asked again; ESCAPE
aborted as before. This matches the installer's own command text.

The installer's questions, read from the command text inside INST-RP-100-C02:PROG (floppy 211065C02-EN-01D, file md5
0e72b25d0ffbce1a067265d1073def81, read as text with bit 7 taken off; RP-SETUP-C02:XCOM md5 2531d84a... holds only
subroutines: termination handling, requirements text, language parsing, segment checks):
- `TERMINAL-STATUS (T), CONTINUE (CR) or ABORT (A) >` - RETURN goes on.
- `Which language(s) should be installed (type ? for explanation). >` - codes LNG_EN .. LNG_PO; the floppy's own language
  (DILNG) is taken from the entered volume name; if the first language given is DILNG, no floppy change is asked.
- `Insert floppy <DIRECTORY> in floppy drive <d>, unit <u>. Hit CR when ready.` and "A floppy is already entered ... hit CR
  when ready" (`>`) - RETURN.
- Questions that mean a resource is short, no documented answer: `Type C (for Continue) or E (for Exit) :` (pages or
  files for SYSTEM or NOTIS), `Type 'C' to continue and 'E' to abort installation :` (free segments, counted from
  LIST-FREE-SEGMENTS), `What do you want to do? (E-exit,C-continue,D-dump segfile)` (segment file space, from
  DUMP-SEG-BIT), `Type 'C' if you want to continue or any other character to Exit.` (user NOTIS missing).
- Last screen: the HENT-MODE line `@MODE (<dir>:<user>)<DUMPFILE>,,` to add, then `Hit CR, when you have read this.` (`>`).
- What it builds: subsystem NOTIS-RP-EN-<version> on segments RPEN0<version> and RPEN1<version> (from its
  DELETE-REENTRANT / CLEAR-SEGMENT lines), from NOTIS-RP0-EN and NOTIS-RP1-EN copied to user NOTIS.

Row NOTIS-RP8 (tools/image/lane2-commands/NOTIS-RP8.cmds) answers RETURN, EN, then RETURN at each later prompt, and
reads which question came. The install writes to the pack copy this time.

## RP8 result: NOTIS-RP C02 installed on real SINTRAN (boot 576, 2026-12-27)

Records WSL ~/mlow-keep/b576-* (transcript, emulator.err, files-before/after/diff); the finished pack is kept as
~/mlow-keep/b576-pack/ND5000.IMG.gz. Set-up as row NOTIS-RP8 (copy of app-wp1u md5 149ab2db, floppy 211065C02-EN-01D
md5 4c149ba1, SYSTEM).

- Answers RETURN, EN, RETURN at the last screen were enough: "Loading the NOTIS-RP subsystem", "The installation of
  NOTIS-RP is completed at 09:36:05", the HENT-MODE line `@MODE (PACK-ONE:NOTIS)RP-100-DUMP-C:MODE,,`, the log file
  (SYSTEM)RP-100-DUMP-C:LOG, "Hit CR", CLEANUP, E N D. None of the resource questions came. The row's spare RETURN lines
  only gave @ (each waited its full time; fix in the next row: wait for "@" after E N D).
- LIST-REENTRANT afterwards: `0B 1B 154B NOTIS-RP-EN-C` added (transcript line 164), besides the subsystems already on
  app-wp1u.
- Files added (files-diff): (SYSTEM)X-COM-001:MODE 184 bytes, (SYSTEM)INSTALL-RP-C:TEMP 288 bytes 4 pages,
  (SYSTEM)RP-100-DUMP-C:LOG 1205 bytes, (SYSTEM)UE-ERMSG-EN-B03:ERR 90880 bytes 45 pages, (NOTIS)RP-100-DUMP-C:MODE 967
  bytes, (NOTIS)NOTIS-RP0-EN-C02:PROG 397312 bytes 72 pages, (NOTIS)NOTIS-RP1-EN-C02:PROG 399360 bytes 71 pages.
  Changed: SEGFIL0:DATA 20088832 -> 20414464 bytes (+325632 bytes = 159 pages of 2048 bytes, same 10000 pages
  reserved), RTFIL:DATA 3394 -> 3426 bytes, SYSTEM-OUTPUT-1:SYMB, PMA-ERS-BUFFER:DATA.
- So the subsystem name to type is NOTIS-RP-EN-C (the installer's DELETE-REENTRANT template is NOTIS-RP-<lang>-<version>).

The sintranx side of this install has not been run yet: it is the next step on sintranx (same answers), to name the
first difference.

### The same install on sintranx (run srp8, m32 md5 3805bfdf, 2026-12-27)

Root ~/notis-lane/sx/rwp1u/root (from app-wp1u md5 149ab2db, as srp3), floppy copy md5 4c149ba1 checked, the same
typed lines as boot 576. **First difference: the installer's MON 244B.** sintranx prints the banner and "Initializing
WAIT approx. 60 seconds" like real, then stops by name:
`[STOP] GetDirEntry (244B) from the ND-100, directory 50B (211065C02-EN-01D on FLOPPY-DISC-1 unit 0): the host gives no
directory record for an entered directory`, `at P=074077: A=000667 D=000027 T=000050 X=000667 B=001141 L=004001`.
On real the install goes on to the TERMINAL-STATUS question. This is the same 244B stop as UE C03 and RG C02 (Q67, BUGS
M207): RP C02 is a third installer on that one case. (The later EN typed at @ gave AMBIGUOUS COMMAND; the reentrant list
there is the test root's, from how the root was made, not compared.)

### Q67: which 244B words the NOTIS-RP installer reads (lane 2 boot 584, row MHR28, 2026-12-27)

Debugger boot by MON lane low, same floppy (211065C02-EN-01D) and installer as boot 576. The stop at P=074077 is the
same call as sintranx's srp8 stop, with the same registers: A=000667 D=000027 T=000050 X=000667 B=001141 L=004001.
Real fills all 21 words at X (000667B-000713B); before the call they were all spaces:

| Word (octal) | 0 | 1 | 2 | 3 | 4 | 5-14 | 15 | 16 | 17 | 20 | 21 | 22 | 23 | 24 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Value (octal) | 100000 | 001145 | 022001 | 002620 | 117732 | "211065C02-EN-01D" | 040000 | 000774 | 040000 | 000776 | 0 | 000462 | 0 | 000001 |

(The record numbers words in decimal 0-20; the table above uses octal word numbers, 0-24B, as the read list does.)

A read watch on those 21 words caught the installer's first 28 reads (P, word in octal): 052261 2, 102152 6, 102155 7,
102170 7, 104164 1, 104166 0, 101417 6, 033672 2, 101422 10, 104130 2, 104135 3, then the same loop again over words
22, 23, 15, 14, 6, 2, 12, 2, 3, then 23, 24, 22, 15, 14. **Words read: 0, 1, 2, 3, 6, 7, 10, 12, 14, 15, 22, 23, 24
(octal).** Not read in that window: 4 (the device table word, 117732B), 5, 11, 13, 16-21. So the installer reads
words from SINTRAN's own part (0-3) as well as from the floppy name. Whether reads after the 28th add other words is
NOT VALIDATED. Record: WSL `~/mlow-keep/b584-dbg.txt`. Plan summary: Q67, in
`docs/measurements/test-system-layout-2026-12-13.md`.

### The 17-character name: real looks it up first (lane 2 boot 585, row NOTIS-UE1C, 2026-12-27)

Set-up as NOTIS-UE1B/boot 425 (NCALC dumped as reentrant NOTIS-CALC-SW-D03 on segment 143B, RESTART 1B; LIST-REENTRANT
transcript line 262). Read from WSL `~/mlow-keep/b585-transcript.txt`:

| Typed at @ (17 characters) | Real SINTRAN L (boot 585) | sintranx (sue11) |
|---|---|---|
| `NOTIS-CALC-SW-D03` (in the reentrant list) | the program starts and prints `QPL10\PL20\PL30\PL40\UE-ERRORMESSAGES not available - Contact System Supervisor  ERRCODE = 56B`, then @ (lines 266-267; the same after LOGOUT and a new login, lines 307-308) | `TOO LONG PARAMETER` |
| `QQQQQ-CALC-SW-D03` (not in the list) | `"QQQQQ-CALC-SW-D03"` / `TOO LONG PARAMETER` (lines 274-276, again 315-317) | not run |

**So real SINTRAN does not refuse a 17-character name by its length.** It finds a reentrant subsystem of that name and
runs it; only a name that is not found gets TOO LONG PARAMETER. sintranx's rule in ndmonlib `mon_command.c` (name part
over 16 characters -> TOO LONG PARAMETER before the reentrant lookup) is therefore wrong for this case; the lookup must
come first. That is the first non-set-up difference sue11 found. The ERRCODE = 56B is the program's own message after
it started (the UE error-message file it looks for); which MON call gave 56B is not read yet (MON trace:
`~/mlow-keep/b585-emulator.err`). Whether the name rule is "lookup, then TOO LONG for any name over 16" or something else
for names that are not found is NOT VALIDATED beyond these two names.

The earlier lane-2 records that answered TOO LONG PARAMETER to this name: **boot 119** (row MLB119, SYSTEM, wp1w-ds pack)
- its DUMP-PROGRAM-REENTRANT printed nothing and the LIST-REENTRANT just before the typed name ends at DS-BACKUP-EN-C02
163B, without NOTIS-CALC-SW-D03 (WSL `~/mlow-keep/b119-transcript.txt` lines 86-116), so it is a not-found case, as
585's QQQQQ line. `~/silent-lane/nc` (user LANE2, 2026-12-25): no LIST-REENTRANT in that row, so not known whether the
name was in the table. The 2026-12-23 application-lane run (`~/app-l2/nclseg`, gone) is known only from an ndmonlib
test comment ("after a NOTIS log-in, with NOTIS-CALC-SW-D03 listed by LIST-REENTRANT"); its row is not in new-planc
(`git log -S nclseg` finds only later commits). Whether user NOTIS gets a different answer than SYSTEM is NOT
VALIDATED; a 585 rerun with a second log-in as NOTIS would settle it.

**Settled by boot 629 (row NOTIS-UE1D, MON lane low's report):** logged in as NOTIS and as SYSTEM, NOTIS-CALC-SW-D03
(in the reentrant table) started and QQQQQ-CALC-SW-D03 gave TOO LONG PARAMETER. So the user does not change it: the
table is looked up before the 16-character check. ndmonlib changed to that order in 6314d94 (old test changed to
the measured result), pushed, CI green; moving the pins is the core lane's job. Checked in WSL
`~/mlow-keep/b629-transcript.txt`: as SYSTEM lines 264-278 and 308-319; as NOTIS (log-in line 341, WHO-IS-ON line
385 `===> 1 NOTIS`) LIST-REENTRANT line 361 lists it on 143B, line 366 the program's ERRCODE = 56B message, lines
374-375 `"QQQQQ-CALC-SW-D03"` / TOO LONG PARAMETER.

### LIST-FREE-SEGMENTS: the worker is LFSEG 061265B (carve + boot 633, 2026-12-27 evening)

This replaces the "worker not found" result in the section below; SFRSY is not it (SFRSY is SEARCH-FOR-RTFIL-SYMBOL).

**Read (carve words, symbols and boot 633's register/D-space record; WSL `~/mlow-keep/b633-lfsdbg2.txt`):**
- **The RT LOADER's command table** is in 037-S3RTD at 002157B-002534B: 79 entries of 3 words (address of the HELP
  text of the name, routine, a flag 0/1). Entry 002275B = (003716B "LIST-FREE-SEGMENTS (<OUTPUT FILE>)", **061265B**,
  0). The neighbours fit: LIST-FREE-RT-DESCRIPTIONS -> 063564B (symbol LFRTD), LIST-SEGMENT-NAMES -> 054676B; and
  entry 002405B = (004714B "SEARCH-FOR-RTFIL-SYMBOL", 063615B SFRSY, 0). So the name match walks this table, with
  the HELP text as the name.
- **061265B carries the RTLO symbol LFSEG.** Its code, with the B-relative words resolved from boot 633 (B = 000255B):
  - LDA ,B -101 / BSKP ONE 0: a mode bit; if set, JMP I ,B 175 (an error exit, not followed);
  - JPL I to 040526B (via the word at 061311B), result stored in ,B 12: the output file (inference from use);
  - ,B -200 = 0 (the segment number); per line ,B -177 = -10B (8 numbers a line) after JPL I ,B 123 (037227B);
  - loop: A = ,B -200; JPL I ,B 132 = **037737B (symbol 7FFSE)**; plain return -> new line and leave through
    ,B 154 (045302B, 7LMON); skip return -> store A in ,B -200, JPL I to **037506B (OCTUT, octal print)**, count.
  - Boot 633 stopped in that print: OCTUT's digit loop (037523B LDD ,B -175; SAD ZIN 3; AAA 60) gave A = 63B, "3"
    of "32", called from 037552B, as the ring shows.
- **7FFSE (037737B), the next free segment after A:** n = n+1; n = 377B is stepped over (word 040004B); n inside the
  range from the words at 000526B to 000527B is stepped over to [000527B]+1 (both are loader work words; their values
  are not read); then JPL I to **037710B (symbol 7SC1)**, which reads segment n's entry:
  - n <= 0 -> plain exit; X = n * 10B + (,B -10) (the multiplier word 040006B = 000010B: **8 words per segment**);
    the end is checked against ,B -22;
  - with T = ,B -11 it loads entry word 6 and entry word 5 by LDATX and stores them in 000463B and 000464B, then
    skip-returns.
  - Back in 7FFSE: word 6 == 0, or word 5 bit 10 set -> a candidate; otherwise next n. A candidate is also
    checked against the mode word ,B -101 (bit 10) and ,B -5 (see the note below); then n goes to ,B -155 and
    7FFSE skip-returns with it.

**So "free" comes from an 8-word-per-segment table that the RT LOADER reads with LDATX (an alternative-page-table
load), at base ,B -10, limit ,B -22, page/bank word ,B -11: free when entry word 6 is 0 (or word 5 bit 10 is set),
skipping 377B and one range held in 000526B/000527B.**

NOT VALIDATED:
- which SINTRAN table that is (GUESS: SINTRAN's segment table; its name and what 100000B with T = 5 addresses are
  not read);
- what entry words 5 and 6 mean;
- what LDATX reads exactly here (alternative page table vs. physical);
- the exact branch order around the mode bit ,B -101 (read once, not traced).

Decoded from boot 633's D space at the stop (B = 000255B): ,B -10 = 100000B (table base added to n*8), ,B -11 =
000005B (the T for LDATX), ,B -22 = 132620B (the end check), ,B -5 = 000130B, ,B -155 = 000032B (n = 32B, the number
being printed), and 000463B = 000464B = 0 (entry words 6 and 5 of segment 32B: word 6 is 0, so "free" fits).
000526B/000527B lie outside the saved range (055B-454B), so they are not read. Note: ,B -5 = 130B does not fit my
reading of it as "the highest number" (free numbers up to 3261B were printed), so that branch is misread or only
applies in the other mode; NOT VALIDATED.

Next step, if needed: read 000526B/000527B, and stop once in 7SC1
(037732B, the LDATX) to read T, X and the two entry words for n = 32B (free) and n = 35B (not free).

### LIST-FREE-SEGMENTS: the table entries read on lane 2 (boot 645, row NOTIS-LFSDBG3, 2026-12-27)

From MON lane low's report and record WSL `~/mlow-keep/b645-lfsdbg3.txt` (base8, SYSTEM):
- **Segment 32B** (X = 100320B): LDATX 6 and LDATX 5 both gave 0, so 000463B/000464B = 0 0 -> free (it is printed).
- **Segment 35B** (X = 100350B): LDATX 6 gave 162010B, LDATX 5 gave 000111B -> not free (it is not printed;
  word 5 bit 10 is clear).
- **Where LDATX reads:** physical word (T << 16 | X) + n with T = 5: at the 35B stop physical words 0x580ED/0x580EE
  held 000111B/162010B (5<<16 + 0x80E8 = 0x580E8, +5 and +6). At the 32B stop 0x580D0-0x580D7 were all 0. So the
  table is 8 words per segment at physical 0x58000 + n*8 (base ,B -10 = 100000B in bank ,B -11 = 5). [measured]
- **The range 7FFSE steps over:** 000526B/000527B = 000400B/001703B, so 400B-1703B are never listed. With 377B also
  stepped over, that is the gap boot 527 printed ("... 376", then "1704 ..."). [measured; the match with 527 is mine]
- **The end:** ,B -22 = 132620B; (132620B - 100000B)/10B = 3262B, so the last number tried is 3261B, the last number
  boot 527 printed. [computed from measured words]
- Also measured: ,B -5 = 130B, ,B -101 = 0 (mode word), PCR 044206B, PVL 2 at both stops.

NOT VALIDATED: what entry words 5 and 6 mean (which SINTRAN table this is), who writes 000526B/000527B and why that
range is kept out, and what ,B -5 = 130B does in 7FFSE.

**Build plan for MON lane low (LIST-FREE-SEGMENTS in ndmonlib's RT-LOADER; proposed, nothing built):**
1. Rule, from LFSEG/7FFSE as read: for n = 1, 2, ... up to the table end: skip 377B; skip the range [526B]..[527B];
   list n when segment n's entry word 6 is 0 (or word 5 bit 10 is set); print each in octal through OCTUT, 8 to a
   line, the line layout as boot 527's file bytes (`~/mlow-keep/b527-out/LFS1-OUT.TEMP`, 6470 bytes, md5
   dcda34c13aca21843dc5e7081332b273).
2. Facts sintranx must carry for this (new data, so the coordinator decides how): the table end (3261B on base8),
   the kept-out range (400B-1703B on base8), and which numbers below 130B SINTRAN itself uses (the entries with word
   6 non-zero; SEGMENTS.JSON holds only segments from 130B up, BUGS M64). One lane-2 dump of physical
   0x58000-0x5DFFF (3262B entries * 8 words) on base8 would give every entry at once.
3. Test first: input = that dumped table plus the two range words; expected = the bytes of LFS1-OUT.TEMP on the same
   pack (boot 527 used wp1w-ds, boot 645 base8: the dump and the expected output must come from the same pack).
4. Open before building: the meaning of words 5/6 (so a segment sintranx makes gets the right word 6), the source of
   000526B/000527B, and the ,B -5 branch.

### UE-AUTOMATIC-LOGIN on sintranx m34 (runs swp6-swp8, 2026-12-27 evening)

Set-up as swp5: a private copy of the test root, plus the 8 lane-2 UE files from `~/notis-lane/uefiles` and without the
five NO-B programs; m34 (`~/m34-sxpin/sintranx`, md5 1323b9931d393e188a19742e63567f75, checked), MCP port 5941
checked free, XMSG link removed. Steps: SET-TERMINAL-TYPE ,93; `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,`;
`UE-FUNC-C START-PROFILE-MANAGER`; a key; ` UE-AUTOMATIC-LOGIN N,1,0`; WHO-IS-ON; LOGOUT; ESC.
- UE-LOAD and START-PROFILE-MANAGER as in swp5 ("UE P.server is started").
- **Stop:** `UE-AUTOMATIC-LOGIN: not done: UE-AUTOMATIC-LOGIN at @ with other than two parameters (one terminal) is not
  built` (swp8 transcript). ndmonlib (`src/support/mon_command_line.c`, ue_automatic_login_off) builds only `Y 0`
  (all terminals, off): its comment says turning it on and the one-terminal form stop by name because "ndmonlib never
  logs in into UE by itself". So the missing part is not a file or a MON call but the UE log-in itself: on lane 2,
  `N,1,n` sets a bit for terminal n, and at the next ESC there SINTRAN runs the command `UE-LOGIN` by MON 317B as user
  USER-ENVIRONMENT (runs nwp5, nwp11 above). After LOGOUT and ESC sintranx gives the normal ENTER prompt.
- swp6 and swp7 lost the first letter to the "Press any key" prompt ("E-AUTOMATIC-LOGIN" -> TOO LONG PARAMETER, the
  not-found case); swp8 typed a leading space. That is my driver's timing, not a sintranx difference.
- **Where UE-AUTOMATIC-LOGIN comes from:** a SINTRAN command, not a file: L07 command table row 239, routine 115537B
  UELGN in 003-S3CP (carve above; also ndmonlib's generated table `mon_s3cp_cmdtable_gen.c` line 247). The floppy
  catalogue (norskdata-software-archive `catalog/floppies.json`) has no file named UE-AUTOMATIC*; it has the UE log-in
  programs UE-LOGIN-C01/C02/C03:PROG (volumes 210518C01-XX-01D, 210518C02-XX-01D, 210518C03-XX-01D) and
  UE-LOGIN-C21:PROG (211090C01-EN-01D).

### LIST-FREE-SEGMENTS: what the L07 carve shows (NOTIS lane, read-only, 2026-12-27)

Asked: find RT-LOADER's LIST-FREE-SEGMENTS worker in the L07 carve, and say what it prints and from which table.
Result: **the worker is not found yet.** What was read, and what is still open:

Read:
- **What it prints** is measured, not carved: boot 527 (above) - the free segment numbers in octal, 8 to a line
  (32 33 34, 132 ..., up to 3261); to TERMINAL the same; `LIST-FREE-SEGMENT,,` the same. The manual (ND-60.051.08
  page 41) says only "the unused segment numbers will be listed on the specified output file", default the terminal,
  and lists LIST-FREE-SEGMENTS among the commands allowed in "image load" mode.
- **No NPL source** of the RT-LOADER is in NDInsight (`SINTRAN/NPL-SOURCE/NPL` has none); the
  `SINTRAN/kernel-browser/npl/L07/004-S3RTL.json` file holds the carved words as data arrays, not source.
- **The command's name** is in the RT-LOADER's data segment 037-S3RTD only as HELP text, at word 3720B
  ("LIST-FREE-SEGMENTS  (<OUTPUT FILE>)", between LIST-FREE-RT-DESCRIPTIONS and LIST-IN-ALPHABETICAL-ORDER). No
  second copy of the name was found in 037-S3RTD or 004-S3RTL (search for "FREE" over both binaries, bit 7 stripped).
  So how a typed name is matched to its worker (a table indexed by the HELP list, or something else) is not read.
- **Symbols with a matching name** in RTLO-SYMBOLS (L07), code segment 004-S3RTL (load base 30000B): `SFRSY` 063615B,
  `SFRS1` 063655B, next to `LFRTD` 063564B. The code there is a loop that counts in B-200 and B-177 and calls
  routines through words B+145, B+154, B+134 and others. Those words could not be resolved: in the only dump taken
  during the command (boot 561, stop in MON 2 at 061405B with B=176200B) they are 0, so that dump's B is not
  the B this code runs with.
- Other texts in 037-S3RTD near the segment file: "FREE PAGES ON SEGMENT FILE:" (word 10637B), "NUMBER OF CONTINUOUS
  FREE PAGES:" (10673B), "NO FREE SPACE ON THE SEGMENT FILE" (12777B). These are about segment file pages, not about
  free segment numbers.

NOT VALIDATED:
- that `SFRSY`/`SFRS1` is the LIST-FREE-SEGMENTS worker (by name only: "S", "FR", "S" fits "segment, free");
- from which table "free" is decided (SINTRAN's segment table in memory, the RT file, or the segment file's own
  directory). Not read.

Caution (MON lane low, from boot 561): the code running on lane 2 is not 004-S3RTL as mapped at those addresses. At
061405B the carve has `LDT ,B -200`, but the running word there is MON 2 (153002B; 133004B in another mapping). So
063615B/063655B may not be where SFRSY/SFRS1 sit when the command runs. Boot 587 dumps all of I and D space at that
MON 2 stop; MON lane low will look for SFRSY/SFRS1's words in it and give the real addresses first.

**Boot 587 (MON lane low, 2026-12-27):** the full I and D space dump at the RT LOADER's first MON 2 (return address
061406B; word 061405B = 153002B, so the right program) does not hold SFRSY or SFRS1: words 063615B and 063655B are
177777B in I space and 0 in D space, and neither routine's first five carved words is found anywhere in the dump
(WSL `~/mlow-keep/b587-lfs-dump.bin`). So the carve addresses do not match the loader running on base8. Whether
LIST-FREE-SEGMENTS runs from another segment that the dump does not hold is NOT VALIDATED. The worker is still not
found.

**Command table and what boot 587's dump holds (NOTIS lane, read-only, 2026-12-27 evening):**
- SINTRAN's own command table (NDInsight `re/command-processor/cmdtable-L07.generated.md`) has no LIST-FREE-SEGMENTS.
  It has `RT-LOADER` (entry 10, record 052147B, routine 071325B XRTLO, class 1). LIST-FREE-SEGMENTS is a command
  of the RT LOADER, typed at its `*` prompt, so it is matched by the RT LOADER, not by SINTRAN's table. [read]
- In the carve, each RT LOADER command name is found exactly once, and only in its HELP text (037-S3RTD words
  3002B-3760B: CLEAR-SEGMENT 3002B, DUMP-SEGFILE-BITMAP 3456B, EXIT-LOADER 3520B, LIST-FREE-RT-DESCRIPTIONS 3671B,
  LIST-FREE-SEGMENTS 3716B, LIST-SEGMENT-NAMES 3756B; the same text again in the resident `MACM-AREA-DATA_rtloader.bin`
  at 141002B-141756B). 004-S3RTL holds none of them. How the RT LOADER matches a typed name (walking the HELP text
  or another table) is NOT VALIDATED.
- **Boot 587's dump is not the RT LOADER's memory.** I matched every 2K-word block of the dump against all carved
  binaries (16-byte samples every 100B words): I space 000000B-023777B is SINTRAN's resident common code, 024000B-037777B
  is segment 046-S3S5PIT, and 040000B-103777B (and 140000B-147777B, 154000B-157777B) is segment 030-S3SM5 at its own
  load address 40000B (shift 0 against the routine map's "loaded at 40000B"). So the MON 2 at 061405B is code in
  030-S3SM5 (named in NDInsight as the ND-500 System Monitor), not in the RT LOADER; D space holds 044-S3IDPIT and
  resident data, and no RT LOADER HELP text. No 16-byte sample of 004-S3RTL is in the dump. [read, by matching words]
- So "the MON 2 at 061405B during LIST-FREE-SEGMENTS" (boots 561, 587) is not the RT LOADER printing. Whether the
  RT LOADER was the program running at all when that stop hit is NOT VALIDATED.

- **Where the RT LOADER really prints (read in boot 527's MON trace, WSL `~/mlow-keep/b527-emulator.err` lines
  10404-10414):** OutByte (MON 2B) at P=037450B (return 037451B), B=000255B, called from L=037552B, printing four
  spaces, "3", "2" - the first free number 32. The carve 004-S3RTL has the same code at those addresses (037450B
  MON 2, 037551B JPL I ,B 161, 037552B JMP I ,B -176). So the carve does match the running loader there; the 061405B
  calls were the ND-500 swapper loader at start-up ("> Loading Swapper", MON lane low from boot 587's trace).
  So SFRSY/SFRS1 (063615B/063655B) may still be the worker; NOT VALIDATED.

Next step: row `tools/image/lane2-commands/NOTIS-LFSDBG2.cmds` (stop at 037450B when A = 63B and B = 255B; read B-200
to B+177 and the trace ring). The older suggestion below is replaced by it.
Older suggestion: the stops at 063615B/063655B and at 061405B are no use (boot 587). Instead, in a debugger boot, stop at
any MON call made while LIST-FREE-SEGMENTS prints (for example the first output call whose A is "3", the first
digit of "32"), and at that stop read the page table (PCR, PIT) to learn which segment the caller's code is in; then
match that code against the carve as above and follow it to the table it reads. Files used: NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/segments/037-S3RTD.bin`,
`re/segments-ref/004-S3RTL/004-S3RTL.asm`, `SINTRAN/NPL-SOURCE/SYMBOLS/L07/RTLO-SYMBOLS.SYMB.TXT`; the boot 561 stop
record WSL `~/mlow-keep/b561-stop.txt`.

### sue10: the same public-read set-up again on m33 (2026-12-27)

As sue9: copy of rb8ue/root with UE-LOAD:MODE's access word 767 -> 1791 (public R), which is boot 425's set-up (boot 539). sintranx m33
(md5 5857483048e6c7ca46bd451cd437b797; ndmonlib 901b930 with the segment fix d52e874). Same commands as sue8/sue9.

- NEW-SEGMENT UESEG: 216 again (loader segments 210B-215B taken; follows the rule).
- **The segment fix works:** the reentrant loads now go to 217B-226B (UE-MENU-C 217B, UE-RUN-C 220B, UE-LOGIN-C 221B,
  UE-FUNC-C 222B, UE-PMAN-C 224B, UE-ME-C 226B); none lands on a loader segment or on UESEG 216. (sue9 on m32:
  213B-222B, UE-FUNC-C on 216B together with UESEG.)
- Up to there every line matches boot 425 apart from the numbers (real UESEG 132, UE-MENU-C 133B ... UE-ME-C 142B) and
  the MASS ADDR. of UESEG (701 against 17763); both come from the root's segment tables, which are the test root's.
- **Next differences, all from the set-up, not from sintranx:**
  - LIST-REENTRANT: real also lists `ND-500 STANDARD DOMAIN: CAT-CAT5-B` and `NC-A` (boot 425); my root's reentrant
    list holds only BACKUP-SYSTEM-I (built so from boot 520), so these two lines are missing.
  - LIST-RT-PROGRAMS TERMINAL: real lists base8u's RT programs (DUMMY, STSIN, RTERR, 1SWAP ...); sintranx lists the
    test root's RT-LOADER.json programs (DSDS, DSBS, IDMS, IDTS) plus the new UEXPS.
  - `(NOTIS)WP-MAIN-N09`: real `NO SUCH SEGMENT NAME`, sintranx `You must log in via USER-ENVIRONMENT`. The test root's
    tables carry the WP segments (WPMAINN 164B ...), base8u's do not; so the program gets further on sintranx.
- So this root cannot take the comparison further. A fair root needs base8u's own segment table, RT programs and
  reentrant list (with the two standard domains); pack2root.sh takes them from the test root today.

## sue11: boot 425's steps on a root built by the partial converter (m33, 2026-12-27)

**Converter** ~/notis-lane/tools/pack2root2.sh (pack2root.sh kept unchanged). Root ~/notis-lane/sx/rb8b/root from base8u
(md5 47111d9d3d6fada3047bb7153b14b54e):
- SEGMENTS.JSON "segments": from `ndtool --segments` of the pack, every segment from 130B up: 130B (no name, 120 pages)
  and 131B DMASEG (58 pages). "file" is written as `UNKNOWN-NOT-ON-PACK` (the pack's segment table has no file).
- SEGMENTS.JSON "reentrant": BACKUP-SYSTEM-I, start 0B, restart 1B, segment 130B - **source: boot 520** LIST-REENTRANT on
  base8u (~/mlow-keep/b520-transcript.txt lines 60-63).
- **Known difference 1, ND-500 standard domains:** boot 520 lists `ND-500 STANDARD DOMAIN: CAT-CAT5-B` and `NC-A` (lines
  61-62), but SINTRANX/STANDARD-DOMAINS.json needs p, tha and file for each, and no record gives them for this pack
  (base8u's DOMAIN-USER has no description file). Not written; so sintranx's LIST-REENTRANT lacks these two lines.
- **Known difference 2, RT programs:** SINTRANX/RT-LOADER.json is written empty (`{"programs": [], "segments": []}`).
  SINTRAN's own RT programs (DUMMY, STSIN, RTERR, 1SWAP ... in boot 425) are not carried: that would be new sintranx
  structure.
- SEGMENTS/ page images: none. DEVICES.JSON and SINTRANX settings/services/initial-commands: still from a copy of the
  test root.
- Added, as in rb8ue (sources and md5s in the rb8ue section above): the 31 USER-ENVIRONMENT files, the 4 NOTIS files,
  (SYSTEM)NCALC-SW-D03:NDPF, USERS.JSON. Every USER-ENVIRONMENT and NOTIS file compared equal to rb8ue's by md5.
- As sue9/sue10: UE-LOAD:MODE access word 767 -> 1791 (public R), which is boot 425's set-up (ndtool --put gives
  public R; boot 539).

**Result** (sintranx m33 md5 5857483048e6c7ca46bd451cd437b797; ~/notis-lane/sx/sue11):
- The segment numbers now match boot 425: `NEW SEGMENT NO: 132` for UESEG; UE-MENU-C 133B, UE-RUN-C 134B, UE-LOGIN-C 135B,
  UE-FUNC-C 136B, UE-PMAN-C 140B, UE-ME-C 142B; later NOTIS-CALC-SW-D03 143B. Every line of UE-LOAD and of the NCALC mode
  file matches boot 425, including the four `SEGMENT NAME NOT DEFINED` for NC1SWD/NC2SWD (sue8-10 cleared them from the
  test root's table instead).
- Differences seen and named, not counted: UESEG's MASS ADDR. 0 (real 17763: no segment file pages model); LIST-REENTRANT
  lacks the two domain lines (known difference 1); LIST-RT-PROGRAMS shows only UEXPS at 100000B (real: SINTRAN's own
  programs plus UEXPS; known difference 2).
- `(NOTIS)WP-MAIN-N09`: `NO SUCH SEGMENT NAME` - **same as boot 425** now.
- **First difference that is not from the set-up:** typing `NOTIS-CALC-SW-D03` (listed by LIST-REENTRANT on 143B).
  - Real (boot 425, after LOGOUT and a new log-in as SYSTEM, SET-TERMINAL-TYPE ,93): the program runs: `QPL10\PL20\PL30\PL40\`
    and `UE-ERRORMESSAGES not available - Contact System Supervisor  ERRCODE = 56B`.
  - sintranx (no LOGOUT between, which sue11 does not do): `"NOTIS-CALC-SW-D03"` / `TOO LONG PARAMETER`.
  - ndmonlib's rule (src/support/mon_command.c, around line 1927): a name part of more than 16 characters gives TOO LONG
    PARAMETER before the reentrant table is looked at; its comment cites a lane-2 record where NOTIS-CALC-SW-D03 gave TOO
    LONG PARAMETER too (application lane, ~/app-l2/nclseg, 2026-12-23). So two real records disagree: nclseg refused the
    17-character name, boot 425 started it. What differs between them (the log-in after UE was loaded, UE being active
    on the terminal, how the line was typed, or the system state) is NOT VALIDATED. I have not read the nclseg record.
  - Checked: ~/app-l2/nclseg does not exist any more, and no transcript under ~/app-l2 contains NOTIS-CALC-SW-D03; so the
    record behind ndmonlib's comment could not be read. A lane-2 row that types NOTIS-CALC-SW-D03 in boot 425's state
    and once without the log-in after UE-LOAD would settle which rule holds.

## Boot 539 (MLB-SYSACC1): SYSTEM on another user's file with public access none (2026-12-27)

Records WSL ~/mlow-keep/b539-* (row by MON lane low; probe nd500-probes/G50V.PLNC, run as SYSTEM). The row set the
access with ndtool before the boot (b539-inputs.txt): (LANE2)G50VA:DATA 0x04FF -> 0x02FF (= 1377B, own RWACD, friend
RWA+D, public none: the UE-LOAD:MODE case), (LANE2)G50VB:DATA 0x04FF -> 0x001F (friend and public none). Result
(transcript, `ND (LANE2)G50V`):
- G50VA read 111B, write 106B, append 110B; G50VB read 111B, write 106B, append 110B.
- So **real SINTRAN also refuses SYSTEM's read open (111B NOT READ ACCESS)** on a file with public none when SYSTEM is
  not a friend. sintranx's 111B for (USER-ENVIRONMENT)UE-LOAD:MODE in sue8 is the same rule as real.
- Then why did boot 425 run UE-LOAD:MODE? Its files were put with ndtool --put (row NOTIS-UE1B), and ndtool --put gives
  a new file 0x04FF (public R): that is the "before" value of both files in b539-inputs.txt. So on boot 425's pack
  UE-LOAD:MODE was public R, not the 767 (1377B) my rb8ue root took from the boot-248 pack's .xat. That 425's own copy
  had 0x04FF is NOT VALIDATED (its pack was not kept); it is what ndtool --put gave in boot 539.
- So the sue8 "first difference" was a set-up difference of my root, and the public read of sue9-sue11 is in fact
  boot 425's set-up. The SYSTEM access rule in ndmonlib needs no change for this case.

## Boot 541 (MLB169E): the installer's 245B answer, Q67 (2026-12-27)

Records WSL ~/mlow-keep/b541-* (dump ~/mlow-keep/b541-dump66.bin, taken at 66B@103361 NTH=1574). Checked in
b541-emulator.err: 1573 calls 66B@103361 come before the first [GRET 245B], and the next line is
`[GMON 66B] P=103361 A=000001 D=101671 ...` - the same call as b528 line 49797. So the dump is at the call right after
the first 245B, as planned.
- **D 651B-664B (245B's 14 words):** `043114 047520 050131 026504 044523 041455 030447 000000 000000 000232 000400 020401
  030656 001146` - **exactly probe MHNE's values (BUGS M209)**: FLOPPY-DISC-1', 0, 000232, 000400, 020401, 030656,
  001146. The installer gets the same 245B answer as the probe.
- D 667B-713B (the 21 words 244B gave just before): `100000 001145 022001 002620 117732 031061 030065 030470 041460
  031455 051527 026460 030504 040000 001146 040000 000776 000000 000462 000000 000001` (word 3 002620 and word 4 117732
  as in the Q67 facts above).
- The install went on to "The UE system will now be loaded and dumped reentrant" (session log line 415).

## LIST-FREE-SEGMENTS: table dump and output from the same boot (boot 653)

The test data comes from one lane-2 run (row NOTIS-LFSDUMP1). It was stopped at 037732B with B=000255B, level 1.

- `b653-segtab.bin` holds physical words 0x58000-0x59FFF, md5 21e8b39ce0f0c4060c5d7fceaf07fb2f. D 000526B = 000400B and D 000527B = 001703B.
- The second LIST-FREE-SEGMENTS (to TERMINAL) printed 918 numbers, 32B to 3261B (transcript lines 78-200).
- Checked by decoding the dump: segment n is free when entry word 6 = 0 or word 5 bit 10 is set, with 377B and 400B-1703B skipped. For n = 1 to 1777B this gives exactly the 228 numbers printed below 2000B. Nothing is missing and nothing is extra.
- All 690 numbers from 2000B to 3261B are printed as free. The dump has no entries past word 0x59E20. Only samples of 0x5A000-0x5DFFF were read (all zero), so it is NOT VALIDATED that every word there is zero.
- The output file (SYSTEM)LFSD-OUT:TEMP was written (6658 bytes) but not kept. Its bytes are not measured.

## UE-AUTOMATIC-LOGIN row (boot 652): did not reach the test

Row NOTIS-UEAL1 stopped in the set-up, before any UE-AUTOMATIC-LOGIN form was typed. After `UE-FUNC-C START-PROFILE-MANAGER` the real machine printed:

    UE P.SERVER: ISAM error in:
               UP Isopf: Open User Profile Database
               Error string: 99
               000113B: Not read and write access
               User Environment har INTE startats.

The row then hung at the "Tryck p} valfri tangent" prompt. Why the profile database could not be opened for read and write on this pack is NOT VALIDATED. The row needs that cause found and the set-up fixed before it runs again.

**What differs on the 652 pack (measured by building the same set-up privately).** I copied base8u (md5 47111d9d...), ran the same quota add and `ndtool --xat --put`, and read the files with `ndtool --stat`.

| UE-USER-PROFILE:DATA | Pack where the server started (wp1w-dsid-rg, nwp8), and the b248 source | After the put (the 652 set-up) |
|---|---|---|
| PUBLIC | NONE | READ |
| FRIEND | READ, WRITE, APPEND, DIRECTORY | READ, WRITE, APPEND |
| OWN | READ, WRITE, APPEND, COMMON, DIRECTORY | the same |
| Pages | 3 (the rest are holes) | 102 |

- UE-TERM-PROFILE is the same.
- The `.xat` file carries access_bits 767 and the hole list, but the put kept neither.
- `ndtool --set-file-access N,RWAD,RWACD` sets the access back as on the source (checked on the private copy).
- Which of these two differences gives 113B on the open is NOT VALIDATED.

**Kept files are packed (2026-12-27).** Every log, trace, dump and disc image over 1 MB in the run folders this page cites (WSL `~/notis-lane`) is now packed with `gzip -9`: 148 files, the base packs in `~/notis-lane/base` among them. Each one keeps its name with `.gz` added. Read them with `zcat`/`zgrep`, or unpack them with `gunzip` before a run uses them.

**Boot 669 (UEAL1 again, access bits set back): the same 113B.** The trace shows which call fails. After the server's MON 317B, MON 50B is called with A=036165 D=000004 T=000002 X=036170, and it returns P+1 with A=000113 (b669-emulator.err, line 20489).

The next difference is the user's friends (`ndtool --friends USER-ENVIRONMENT`):
- On the pack where the server started (wp1w-dsid-rg), USER-ENVIRONMENT has two friends: SYSTEM [0] RWA-D and RT [5] RWA-D.
- On base8u, the base of 652 and 669, it has no friends.
- The profile files give PUBLIC no access, so a program running as RT or SYSTEM has none to them there.

NOT VALIDATED until a run: that the missing friends are the cause. The fix to test is `ndtool --friendadd USER-ENVIRONMENT:SYSTEM:RWAD` and `--friendadd USER-ENVIRONMENT:RT:RWAD` in the prep.

## sue12: the 17-character name on sintranx m36 (2026-12-28)

sue11's steps on the same root (a copy of ~/notis-lane/sx/rb8b/root), with sintranx m36 (md5 246739c98ffa0f573c64b909e03da641). That build's ndmonlib 0e91245 contains 6314d94 (checked with `git merge-base --is-ancestor`). Run folder ~/notis-lane/sx/sue12, transcript lines 263-283.

| Typed at @ | Real SINTRAN L (boot 585) | sintranx m36 (sue12) |
|---|---|---|
| `NOTIS-CALC-SW-D03` (listed on 143B) | `QPL10\PL20\PL30\PL40\UE-ERRORMESSAGES not available - Contact System Supervisor  ERRCODE = 56B` | the same |
| `QQQQQ-CALC-SW-D03` (not listed) | `"QQQQQ-CALC-SW-D03"` / `TOO LONG PARAMETER` | the same |

**The name difference is gone.** The next step from here is the UE log-in, which waits on the UE-AUTOMATIC-LOGIN measurement (NOTIS-UEAL1 rerun with USER-ENVIRONMENT's friends).

**Boot 677 (UEAL1 with USER-ENVIRONMENT's two friends added): the profile server starts.** b677-session.log line 215: `1988-12-16 09:37:04 UE P.server is started`. No call in the MON trace returns 113B. So the missing friends were the cause of 652 and 669. The run then hung at its first terminal-2 RETURN, which came more than 60 s after the log-in (nd100x's telnet timeout). The row is fixed and runs again as boot 691.

## sue13: the UE profile-server start on sintranx m36, call by call against boot 677 (2026-12-28)

**Set-up** (~/notis-lane/sx/sue13, script ~/notis-lane/tools/notis-sue13.sh, sintranx m36 md5 246739c98ffa0f573c64b909e03da641):
- A copy of the rb8b root.
- USERS.JSON gives USER-ENVIRONMENT the friends `SYSTEM=RWAD,RT=RWAD`, as on real (wp1w-dsid-rg, b248).
- The three SYSTEM files boot 677 had, taken out of the b248 pack with `ndtool -x --xat`, md5s equal to b652-inputs-md5.txt: UE-ERMSG-EN-D00:ERR ad15fc0a..., UE-ERMSG-SW-D00:ERR 272bdf45..., UEER-RENAME-D00:PROG 45293a5c....
- Steps: SET-TERMINAL-TYPE ,93, SET-AVAILABLE, MODE UE-LOAD, then `UE-FUNC-C START-PROFILE-MANAGER`.

**Two set-up faults found on the way:**
- Without the three SYSTEM files, the server printed `Cannot open the error message file: UE-ERMSG-EN-D:ERR`. The rb8b root has only UE-ERMSG-EN-C05.
- My driver's leading space (` UE-FUNC-C ...`) made sintranx read the line and run nothing. The `x` typed next then started the XMSG command program. Whether real SINTRAN ignores a leading space is NOT VALIDATED.

**Result:**
- The screen is the same as boot 677: the QPL line, VÄNTA, `UE P.server is started`, then the "press any key" text.
- **Calls:** UEXPS's sintranx log (614 calls) was compared with boot 677's `[GMON]/[GRET]` lines, starting at UEXPS's first call (MON 34B, 145613B), matching each call by number and address. Calls #1 to #543 are the same, registers in and out.
- **First difference: #544, MON 200B (XMSG), return to 146323B,** with in A=002000 D=135507 T=000002 X=037154 on both sides.

  | Call | Real out (b677-emulator.err line 23500) | sintranx out |
  |---|---|---|
  | #544 | A=161616 | A=161610 |
  | #545 (in A = #544's out, T=000012) | A=000011 | A=000001 |

  The other registers are equal.
- **After that the order differs:**
  - Real: the T=040015 call returns A=000011 T=000000 at once. The server waits in MON 104B while another program, at P=0026xxB, takes the 12-byte message "*UEXPM" and answers. Only then does the next T=040015 give A=022323 D=161616.
  - sintranx: the first T=040015 already answers A=020271 D=161610.
- **What the two values mean is NOT VALIDATED:** #544's A is a value the server passes back as an XMSG port, and #545's A is used as X and A in the following calls.

**Route:** XMSG is Ronny's work, so this goes to him through the coordinator. No change was made.

## sue14: the UE-AUTOMATIC-LOGIN forms on sintranx m36, after the server start (2026-12-28)

Same set-up as sue13, run folder ~/notis-lane/sx/sue14 (logs gzipped). After "UE P.server is started" and a key:

| Typed | sintranx m36 |
|---|---|
| `UE-AUTOMATIC-LOGIN N,1,39` | arrived as `E-AUTOMATIC-LOGIN N,1,39`: the "press any key" prompt took the U (my driver's timing), so `TOO LONG PARAMETER`. Not a result. |
| `UE-AUTOMATIC-LOGIN N,0,39`, `N,2,39`, `N,1,0` | `not done: ... with other than two parameters (one terminal) is not built` |
| `UE-AUTOMATIC-LOGIN Y,1` | `not done: ... only Y 0 (all terminals, off) is built` |
| `UE-AUTOMATIC-LOGIN Y,0` | accepted, no text |
| `WHO-IS-ON` (after each form) | `1 SYSTEM`, `36 SYSTEM`, `670 SYSTEM` |
| `LOGOUT`, then ESC | `--EXIT--`, then SINTRAN's own `ENTER` (no UE log-in form) |

- **The XMSG difference (#544/#545, Q150) shows nowhere on the screen** up to here.
- **sintranx stops by name on every form except Y,0**, as ndmonlib says it would. These are not compared with real yet: real's answers come from boot 691.
- **Not checked:** whether real also shows terminals 36 and 670 in WHO-IS-ON.
- **The leading-space case is dropped:** it came from my own driver, and nothing in NOTIS types a leading space.

## UE-AUTOMATIC-LOGIN on real SINTRAN, every form (boot 691, 2026-12-28)

Row NOTIS-UEAL1, base8u with USER-ENVIRONMENT's friends SYSTEM and RT, console logged in as SYSTEM. Terminal 2 is terminal 39 (telnet).
- The profile server started: `UE P.server is started` at 09:37:11.
- Read from WSL `~/mlow-keep/b691-transcript.txt` lines 224-503. "ESC on 39" is what terminal 39 showed at the next ESCAPE.

| Form typed at @ | Console answer | ESC on 39 / effect |
|---|---|---|
| `N,1,39` | `@`, no text | the UE log-in: `V ä n t a ...`, the list of terminal types, `What is your terminal type?`. WHO-IS-ON: `39 USER-ENVIRONMENT`. |
| (ESC again on 39) | - | `UE login. Error in: Login: Vtinit` / `Status: The user input 'ESC' when prompted for her/his terminal type` / `-- UE -- <time>` / `--EXIT--` |
| `N,0,39` | `@`, no text | the UE session still open from before ended at ESC (as above). The next ESC gave SINTRAN's own `ENTER`, so it is **off**. |
| `Y,1` | `@`, no text | the UE log-in again, WHO-IS-ON `39 USER-ENVIRONMENT`: **on for all terminals** |
| `Y,0` | `@`, no text | after the open UE session ended, ESC gave `ENTER`: **off** |
| `N,2,39` | `ILLEGAL PARAMETER`, `@` | (not changed) |
| `UE-AUTOMATIC-LOGIN` alone | asks `ALL TERMINALS ? ` (N), then `ENABLE=1/DISABLE=0: ` (1), then `TERMINAL NUMBER: ` (39), then `@` | the UE log-in on 39: the same as `N,1,39`. **This settles the question order** (all terminals, then enable, then terminal number). |
| `N,0,39` while 39 sits in the UE log-in | `@`, no text | WHO-IS-ON still shows `39 USER-ENVIRONMENT`: the session already open is not ended |
| `N,1,0` | `@`, no text | after the console's `LOGOUT` (`--EXIT--`), ESC on the console drew the full UE screen (`QPL10...`, `09:47:42 16. December 1988 ND-210518-C03`). So **terminal 0 means the terminal the command is typed on**. |

- WHO-IS-ON on real always listed `1 SYSTEM`, `670 SYSTEM` and, when on, `39 USER-ENVIRONMENT`.
- After this the row's own log-in, `Y,0` and WHO-IS-ON were typed into the console's UE screen (`Lösenord måste anges`), so they are not results.

**Against sintranx m36 (sue14)** ndmonlib builds only `Y,0`. The real behaviour of every other form is in the table above:
- `N,1,39`, `N,0,39`, `Y,1` and `N,1,0` stop by name in sintranx. On real each answers `@` and changes the log-in.
- `N,2,39` stops by name in sintranx. Real answers `ILLEGAL PARAMETER`.
- The questions form was not typed on sintranx.
- The UE log-in at ESC is not reached on sintranx.
- sintranx WHO-IS-ON also lists `36 SYSTEM`, which real does not. What terminal 36 is in sintranx is NOT VALIDATED.

## What terminal 36 in sintranx's WHO-IS-ON is (2026-12-28, run sx/sw36, m36)

**It is sintranx's own "TERM 1" window,** the desktop terminal the app opens at start for `--user SYSTEM`.

Measured on m36 (md5 246739c9...), rb8b root copy, run folder ~/notis-lane/sx/sw36:
- Before any log-in, the MCP server lists one window, `1 TERM 1`, and one session, `[1, "SYSTEM", "desktop", "active"]`.
- After the console log-in, WHO-IS-ON typed on the console shows `===> 1 SYSTEM`, `36 SYSTEM`, `670 SYSTEM`.
- The same command typed into the TERM 1 window shows `1 SYSTEM`, `===> 36 SYSTEM`, `670 SYSTEM`.

Why the number is 36, read in the code:
- sintranx `src/app/main.c`: every terminal window that is not the console makes a session with `sx_session_create`.
- `src/run/run.c` `session_init_call` gives that session the first terminal in SINTRAN's terminal list that is neither the console (1) nor a TAD.
- ndmonlib `mon_session_add_why` makes the same choice.

**Would real show it for the same set-up?** The real lane-2 runs have no such window. Boot 691's console WHO-IS-ON showed only `1 SYSTEM`, `670 SYSTEM` and, when it was logged in, `39 USER-ENVIRONMENT`. So the extra line is a difference in the set-up on the sintranx side (one more terminal is logged in), not in WHO-IS-ON. On real, a user logged in on terminal 36 would show the same line. NOT VALIDATED: that 36 is the first free terminal in real L07's terminal list.

**sue15 (m36, TERM 1 closed, the script for the m37 rerun):** ~/notis-lane/tools/notis-ue-forms.sh BIN MD5 RUN. The driver closes window 1 first (`CLOSE_WINDOWS=1`).
- WHO-IS-ON now shows `1 SYSTEM` and `670 SYSTEM` only, as on real.
- The first stop on m36 is `UE-AUTOMATIC-LOGIN N,1,39`: "not done: ... with other than two parameters (one terminal) is not built". Real (boot 691) answers `@` and turns UE log-in on for terminal 39.
- The questions form also stops by name on m36 (real asks ALL TERMINALS / ENABLE / TERMINAL NUMBER).
- The "press any key" prompt takes the first letter of the next line, so the script types a spare WHO-IS-ON there. Run folder ~/notis-lane/sx/sue15 (60 MB, logs gzipped).

## sue16: every UE-AUTOMATIC-LOGIN form on sintranx m37, against boot 691

sintranx m37 (`/home/ronny/m37-sxpin/sintranx`, md5 869766658e882be08565b2c85c2f2f6e; sintranx 0abffd5 = nd100x 1c5b2c5 + nd500x a229652 + ndmonlib cdbd475). Same steps as sue15 (`notis-ue-forms.sh`, TERM 1 window closed). The profile server started ("UE P.server is started"); WHO-IS-ON showed only terminals 1 and 670.

| Form | Real SINTRAN (boot 691) | m37 (sue16) | Same? |
|---|---|---|---|
| N,1,39 | @, UE log-in at ESC | stops by name: "with other than two parameters (one terminal) is not built" | no (first stop) |
| N,0,39 | @ | @ | yes |
| Y,1 | @, UE log-in at ESC | stops by name: "only Y 0 (all terminals, off) is built" | no |
| Y,0 | @ | @ | yes |
| N,2,39 | ILLEGAL PARAMETER | ILLEGAL PARAMETER | yes |
| no parameters | ALL TERMINALS ? / ENABLE=1/DISABLE=0: / TERMINAL NUMBER:, then @ | the same three questions, in the same order; with N,1,39 as the answers it stops by name, as N,1,39 does | questions yes; answer N,1,39 no |
| N,1,0 | @ (acts on its own terminal) | stops by name: "other than two parameters (one terminal) is not built" | no |

All three stops are the forms that turn automatic log-in ON (Q146, still open). Every OFF form and the illegal form match boot 691.

## NOTIS programs one at a time on sintranx m37 (2026-12-28, runs sx/sp1 to sx/sp3)

Same m37 binary and root set-up as sue16 (`notis-prog.sh`, TERM 1 window closed), logged in as SYSTEM on the console.

- **LED (sp1):** `ND LED-FORTRAN-A01`, then `HELLO500`, `HELP`, `EXIT` - the keys of lane-2 boot 692 (there on terminal 39, also as SYSTEM). Every LED screen line is the same as in boot 692: the "Home Command Window May 26, 1987." header, "No such command." for HELLO500, the whole HOME COMMANDS help list, and "<Exit LED Editor>" back to @. No stop.
- **QED (sp3):** the keys of row MLA-QED2. Every answer matches lane-2 boot 505 (`~/mlow-keep/b505-transcript.txt`): 15 WORDS WRITTEN, 15 WORDS READ, 1 SUBSTITUTION, X prints QEDT2, the changed lines, FILE-STATISTICS "1 PAGE , 30 BYTES IN FILE". No stop.
- **PED (sp3):** the keys of row MLA-PED2. Every answer matches lane-2 boot 514 (`~/mlow-keep/b514-transcript.txt`): "2 lines read (29 bytes)", the update question, "2 lines written (29 bytes)", "EXIT ND Program Editor", then XIT to @ as "NO SUCH FILE NAME" (the same on real), QED 14 WORDS READ and both lines, "1 PAGE , 29 BYTES IN FILE". PEDIN:SYMB and PEDOUT:SYMB md5 b1ae7498b745219a0deedd3aae622792, the same as the m31 run. No stop.
- **NOTIS-WP:** not run. On real it starts only inside a User Environment session (lane-2 nwp1: "You must log in via USER-ENVIRONMENT" from a plain log-in; nwp8: it starts from the UE menu's "Go to SINTRAN"). The only measured way into that session is the UE log-in at ESC after UE-AUTOMATIC-LOGIN is turned on (boot 691), and on m37 every "on" form stops by name (sue16). So NOTIS-WP's first stop on m37 is that one: UE-AUTOMATIC-LOGIN on, core lane, waiting on Q146. Starting UE-LOGIN-C by hand at @ was not tried: real SINTRAN was never measured doing that, so there is nothing to compare it with.
- (Run sp2 is void: the backslash keys were lost on the way into WSL, so QED never left its add mode. sp3 is the same run with the keys passed through a script file.)

## The other NOTIS programs on sintranx m37 (2026-12-28, runs sx/tr1 to sx/tr24)

m37 md5 869766658e882be08565b2c85c2f2f6e, a private copy of the shared test root (XMSG link removed, TERM 1 window closed), SYSTEM on the console, each program typed as `(NOTIS)NAME` (`~/notis-lane/tools/notis-tr.sh`). Programs with prompts: name, `53`, `HELP`, ESCAPE (the old n-runs' input). Silent programs: name, ESCAPE, WHO-IS-ON (lane 7's MLC69 rows, boots 390 to 410).

| Program | Real record | m37 | Same? |
|---|---|---|---|
| DS-SUBSTITUTE | n1 | `USER BREAK AT 24562B` | yes |
| ID-SETLNG-1-B03 | n3 | `Binary file (:D100):`, `:PROG file name (:PROG):`, NO SUCH FILE NAME | yes |
| ID-TSSERVER-B03, ID-USSERVER-B03 | n4, n5 | `NO ROUTINEERROR HANDLER, ERRETURN=000123B` | yes |
| BG-RAST-C04 | n6 | back at @ at once | yes |
| DS-SUPPORT-D04 | n8 | "Unknown name (of server or system)", the version line, the three questions, `>>> ESCAPE <<<`, `EXIT  NOTIS-DS Support` | yes |
| IR-SERVICE-SW-G3 | n11 | the Swedish function list, "Otill}ten funktion." for 53 and for HELP | yes |
| IR-SERO, IR-EDIT, WP-SPOL, DS-SEG1, DS-SEG2, BA-SEG1, DRAW2, NCALC-S2, BG-PR1/2/3, BG-UI1/2, ID-UTIL-B04N, IR-DB, IR-START, TF-UTIL, WP-CMD/EDITOR/IO/RES | n9, n10, n14 to n16; boots 390 to 410 | print nothing; the MON log ends in the loop 27B, 323B, 34B, 33B (about 80000 calls in 30 s where the program held the terminal) | yes: what they print and which calls they make. The ESCAPE outcome (held, or USER BREAK at 0B to 41B) is not compared, under M129 |

**ESCAPE at HELP's `COMMAND:` question: no difference on m37 (the line written here first is withdrawn).** A clean run (sx/tr40: `HELP`, ESCAPE, `WHO-IS-ON`) gives `COMMAND:`, then `@`, as real does (l2/bp). sintranx 3f657d4 (23 Dec) fixed ESCAPE at a command's question, and m37 has it. In the combined run tr1, ESCAPE at `COMMAND:` also gave `@` twice (after ID-TSSERVER and ID-USSERVER). Only once, after BG-RAST-C04, did the next line become HELP's command (`OUTPUT FILE:`, NO SUCH FILE NAME). Why that one ESCAPE was not taken is not known. I wrote that case up as a difference before checking it against a clean run.

**Not run here:**
- NOTIS-WP, NOTIS-DS, DS-BACKUP: need a User Environment session (NOTIS-UEHL1 is queued for WP).
- DS-SERVICE-D04: its first difference is the XMSG 200B answer (Q150, XMSG parked).
- NOTIS-TF (real record boot 469, row NOTIS-TF1) and NOTIS-IR (row NIR): each needs a root made from its own pack. Next.
- BG-PR0 and DRAW0: set-up questions already open (segments; Q59).
- (Run tr1 ran every program in one session. Only its first five programs count, because of the HELP difference above.)

**NOTIS-TF and NOTIS-IR on m37** (the same runner, a private copy of the shared test root):
- **NOTIS-TF (run sx/tr30):** `(NOTIS)TF-MAIN-N09` prints "Failed to read Conversation Language from User Environment", "NOTIS-TF version N09 ND-210079  1988-12-06" and "Drawer name:". ESCAPE gives `USER BREAK AT 2176B`. That is the same text and the same break address as real boot 469 (`~/mlow-keep/b469-transcript.txt`, row NOTIS-TF1). The root is the test root, not boot 389's pack (I had meant to use sds32's root, but the runner change failed, so the test root was used). The programs and NOTIS-NTX-WP:INIT are the same files. Same: yes.
- **NOTIS-IR (run sx/tr31):** `MODE (NOTIS)IR-100-DUMP-G:MODE,TERMINAL` loads it (LIST-REENTRANT shows NOTIS-IR-SW-G on 172B and IR-SERVICE/UPDATE/SPADOK on 173B to 175B). `NOTIS-IR-SW-G` writes ESC Q, PL10 to PL40, the banner `NOTIS-IR-100 - Ver. G03 - 1987-11-01` on row 2, the ruler on row 3, `16` on row 25, `Formul{rsdatabasen finns inte` on row 2 and `IR:` on row 1. That is the same byte order as real (row NIR, lane-c round 9, the row "after type 93"; the root has a terminal type, so no type question, as in that table). Same: yes. Not compared: the `93` typed at `IR:` gave "Ok{nt kommando", and ESCAPE did not end the program (it waits in MON 310B). The real run typed 93 at the type question instead, so it has no record of either.

**Two more on m37** (2026-12-28; both have a real lane-2 record and had no sintranx compare on m37):
- **ID-SERVICE-B03 (run sx/tr41, real l2/n2c):** the version line `NOTIS-ID Service Program. Version B03 JUNE 17, 1987`, `ID-Service:`, the three lines about the error-message system, `ID:`, then "ID-Service: No such command" for 53, `Command :` for HELP and `USER BREAK AT 2176B` at ESCAPE. Same as real, line for line.
- **CONVERT-A-TO-B (run sx/tr42, real l2/nconv2):** taken off floppy ND-10530 B (archive image md5 66f9a14c..., checked after gunzip; ndtool --xat -x, file md5 69ab6d440b34b9298c52831c423ec16e) into NOTIS on a private test-root copy. `NOTIS-CALC-A (old) File Name :`, NOSUCH-FILE, "Cannot open the old file (:CALC) !", `@`, and ESCAPE at @ gives `@`. Same as real.

## DRAW1-B04 and DRAW3-B04 on m37, ready for rows NOTIS-DRAW1 and NOTIS-DRAW3 (2026-12-28, runs sx/tr50, sx/tr51)

The steps of the rows: `(NOTIS)DRAW1-B04` / `(NOTIS)DRAW3-B04` (as SYSTEM, on a private test-root copy), ESCAPE, WHO-IS-ON. Transcripts and MON logs kept in WSL `~/notis-lane/sx/tr50` and `tr51`.
- **DRAW1-B04:** prints nothing. The MON log has 11886 calls, all 34B, 33B, 27B and 323B (2972/2972/2971/2971). ESCAPE gives `USER BREAK AT 22B`, then @.
- **DRAW3-B04:** prints nothing. 91891 calls, all 34B, 33B, 27B and 323B. ESCAPE gave no @ (it kept the terminal; the runner stopped its own sintranx by PID).
- Both are the silent loop of the other NOTIS parts (DRAW2, boot 391). The ESCAPE outcome is not compared (M129).

**MON calls in their static scan that sintranx m37 does not carry out.** Read in the code: ndmonlib cdbd475 (m37's pin) `src/core/mon_calling.c`, `mon_calling_gen.c`, and nd100x 1c5b2c5 `src/ndmon/nd100x_ndmon.c`. The site lists come from `tools/mon-usage/mon_usage.py`'s `prog_regions` and `nd100_sites` on the two test-root files. Static sites include data words that only look like MON, so a site is not proof of a call (the tool's own note).
- **141B DeviceControl** (DRAW1, 1 site); **156B** (DRAW3, 1); **203B** (DRAW1, 1); **204B** (DRAW1 3, DRAW3 3); **370B** (DRAW3, 1). None has an entry in ndmonlib's ND-100 call table (`mon_nd100_calls`, octal index), and nd100x registers no handler of its own for them. So an ND-100 program that reaches one goes to `mon_nd100_no_form` and stops by name: "MON nB from an ND-100 program is not built". The registry marks 141B NOT_IMPLEMENTED (its handler is a stub that sets error -1). 156B, 203B, 204B and 370B have no registry entry at all.
- **33B AltPageTable, 34B NormalPageTable:** marked NOT_IMPLEMENTED in ndmonlib's registry, and the ndmonlib handlers are stubs, but they are not used. nd100x registers its own handler (`ndmon_alt_page_table`, `mon_nd100_set_host_call`), and that is what answered the 33B/34B calls in tr50/tr51 ("P+1, ok"). One stop by name inside it: 33B from an RT program with a page table other than 1 or 2 ("not measured").
- **Not read:** the calls marked IN_PROGRESS in the scan (most of the others) may stop by name for some of their forms. That is decided inside each handler, and I did not read them one by one.
- In tr50/tr51 none of these was reached: the logs hold only the four loop calls.

## NOTIS-UEHL1: UE-LOGIN-C started by hand (real boot 737 against m37 run sx/sp10, 2026-12-28)

**Real (boot 737, `~/mlow-keep/b737-transcript.txt`):** yes, UE-LOGIN-C can be started by hand at @, as SYSTEM, with no UE-AUTOMATIC-LOGIN. It draws the UE header. After SYSTEM, UEPASS and RETURN, the main menu (HUVUDMENY) comes up. `7` (G} till SINTRAN) gives `@` inside the UE session. `NOTIS-WP` starts ("Initializing", the menu bar, the ruler), and NTEST gives the Store line with "0 l..." as in nwp8. ESCAPE did not leave NOTIS-WP: the WHO-IS-ON after it went into NOTIS-WP ("Unknown command", NO SUCH FILE NAME). So this is a way into NOTIS-WP that does not need Q146.

**m37 (run sx/sp10, `notis-prog.sh`: rb8b root copy with the UE files and the USER-ENVIRONMENT friends, the same keys):** UE-LOGIN-C starts and draws the same header. Then it writes "Beg{rt huvudanv{ndaromr}de finns inte - du kan inte logga in p} detta system" ("the requested main user area does not exist - you cannot log in on this system"). After SYSTEM/UEPASS it writes "Ok{nt anv{ndarnamn/l|senord" ("unknown user name/password"). The menu never comes, so NOTIS-WP is not reached.

**Call by call** (`~/notis-lane/tools/notis-cmp2.py`, SEQ=1, sintranx log `UE-LOGIN-C-20261228-152620-T1-3.LOG.gz` against b737-emulator.err from line 13539). The clock calls 11B/113B and the clock value carried on into 30B are left out.
- #1 to #25 match in order, return points and registers.
- **#26 to #37 MON 200B (XMSG), the exchange with the profile server UEXPS:** the same order and return points, but the answers differ. The pattern is the one of Q150: sintranx gives A=161610B where real gives 161616B, and A=2 where real gives 12B. At **#33** a different message comes back: sintranx out A=020216B D=161610B X=001512B, real A=022356B D=161616B X=000240B (a 1512B-byte against a 240B-byte message).
- **#38:** sintranx calls MON 312B at 151206B, and real has no such call there. From the 200B answers on, the program takes another path, which ends in the "main user area" message.
- So the first difference is the XMSG answer from the profile server: Q150, XMSG parked (Ronny's). The set-up also differs: the real pack is wp1w-dsid-rg, and m37 uses the rb8b root with the UE files from b248. Whether the profile server's answer differs because of the set-up (its profile data files) or because of the XMSG emulation is NOT VALIDATED.

## NOTIS-IR2: NOTIS-IR at its IR: line (real boot 738)

Real (`~/mlow-keep/b738-transcript.txt`): the terminal-type list includes 53 ("Tandberg TDV 2200/9 ND-NOTIS"). 93 at the type question gives the banner, the ruler, `16` and "Formul{rsdata...", as in NIR. Then `93` typed at IR: gives "Ok{nt kommando" on row 2. Every later key (ESCAPE, WHO-IS-ON, SLUT, EXIT, ESCAPE, WHO-IS-ON) is added to the same input line after the 93 ("93WHO-IS-ONSLUTEXIT..."), each time with "Ok{nt kommando" again, and no @ came back before the run ended. So on real, ESCAPE does not end NOTIS-IR at IR:, and neither SLUT nor EXIT did. m37 did the same (run sx/tr31): "Ok{nt kommando" for 93, the next line added after it ("93WHO-IS-ON"), and ESCAPE not ending the program (it waits in MON 310B). Same, as far as both runs go. What ends NOTIS-IR is still not known.

**Set-up ruled out (run sx/sp11, m37, 2026-12-28).** The same steps on a root made from the same pack boot 737 used: `~/notis-lane/sx/rwp1wds-re/root`, built by `pack2root2.sh` from wp1w-dsid-rg (pack md5 438d034f474a62de81c245de9ff4f552). Its files, USERS.JSON and the UE files all come from the pack, USER-ENVIRONMENT friends SYSTEM=RWAD,RT=RWAD, no files added from b248. `notis-prog.sh` got a ROOT= option for this. The result is the same as sp10: "Beg{rt huvudanv{ndaromr}de finns inte..." and then "Ok{nt anv{ndarnamn/l|senord". Call by call, #26-#37 MON 200B differ in the same way (161610B against 161616B, 2 against 12B; #33 returns 1512B bytes against real 240B), and #38 MON 312B at 151206B is again not on real. What this root still does not carry (`pack2root2.sh` header): SINTRAN's own RT programs and the segment page images. **For Q150: the profile server's XMSG answer differs with the pack's own files too, so the difference is on the XMSG side (parked), not in the user files.**

## DRAW1-B04, DRAW3-B04 and NOTIS-RG1-EN-B: real boots 744, 745, 746 against sintranx m38 (2026-12-28)

**Real** (`~/mlow-keep/b744-*`, `b745-*`, `b746-*`, on base8u md5 47111d9d..., logged in as NOTIS): none of the three programs prints anything. After ESCAPE, WHO-IS-ON got no @ within 30 s in all three. The RG1 file is 150005cec6faaf69211c0eba90218f96, from floppy 10193B00-EN-0 (image md5 9b0d87dc...).

**sintranx m38** (`/home/ronny/m38-sxpin/sintranx`, md5 aa265b9fe0278d5579a5003eb1b8475c): runs sx/tr52 (RG1), tr53 (DRAW1) and tr54 (DRAW3). The root is a copy of the test root with NOTIS/NOTIS-RG1-EN-B:PROG added. I took that file off my copy of the same floppy (`~/notis-lane/fl/rg-b00/img`, md5 9b0d87dc... checked; the file is under FLOPPY-USER), and its md5 is 150005ce..., the same as boot 746's. SYSTEM types SET-TERMINAL-TYPE ,93, then `(NOTIS)<program>`, ESCAPE, WHO-IS-ON. All three print nothing, ESCAPE gives no @, and each sintranx was stopped by its PID at the end. The last 300 calls are MON 34B, 33B, 323B and 27B, 75 of each, the same loop as on real.

**Call by call** (`notis-cmp2.py`, SEQ=1, from the program's first MON 34B at 000013B):
- **RG1:** sintranx calls #3-#2396 match real in order.
- **DRAW1:** #3-#34404 match.
- **DRAW3:** #3-#36436 match.
- In each, the last of those calls is the real trace's last MON call, a 323B at 000304B whose return the real trace does not hold, because the run ended there. So everything real recorded matches.
- Calls #1-#2 differ only in the registers left over from before the start (real D=124B T=1 X=24B, sintranx 0). That is the start-up register difference already known.

So all three programs are the same up to the end of the real record.

**The ESCAPE outcome is not compared (M129).** For the record, it was the same this time: no @ on either side. On m37, DRAW1 had given USER BREAK AT 22B (run tr50).

Two sintranx processes running at the time (ports 5897 and 5898, roots under ~/ts62-work) are another lane's; I did not touch them.

## What the silent loop waits for (DRAW1, DRAW3, RG1), and what ends NOTIS-IR (2026-12-28)

**The loop, read in the code.** I disassembled DRAW1-B04:PROG from the sintranx test root with nd100-dis, on a byte-swapped copy (the tool reads the words the other way round; file word = address + 400B). DRAW3-B04 starts with the same words.
- At 12B-14B the code calls MON 34B, then MON 33B with A=240B, and copies its data.
- At 45B it calls MON 27B (its own RT description into a buffer at 26B), then takes the segment number from that buffer.
- At 303B it calls MON 323B with list (SegmentNo 0, 0, 77B, 100B, 0), which is the same in the sintranx log, words 20B-24B.
- 323B returns, and the code EXITs to L=57B. At 57B it jumps through word 2, and word 2 is 0, so it goes back to the start.

So with segment number 0 the start code goes round for ever. That is the same on real and on sintranx.

**What it waits for.** NOTIS/DUMP-DRAW-B-100:MODE (read with the parity bit taken off) installs DRAW like this:
- DUMP-PROGRAM-REENTRANT NOTIS-DRAW-B (NOTIS)DRAW0-B NDR0B;
- LOAD-REENTRANT-SEGMENT (NOTIS)DRAW1-B NDR1B, DRAW2-B NDR2B and DRAW3-B NDR3B.

DRAW1, DRAW2 and DRAW3 are segments of the program NOTIS-DRAW-B, not programs of their own. Running them at @ can only give this loop. New row `tools/image/lane2-commands/NOTIS-DRAW4.cmds` runs that load file on base8u as SYSTEM and then starts NOTIS-DRAW-B.

**RG1:** NOTIS-RG1-EN-B makes the same 34B/33B/27B/323B calls from the same addresses. Its install file INST-RG-EN-100:COM (floppy 10193B00-EN-0) puts it in through a DUMP-RG-<language>-<version>-100:MODE file that it writes itself, as a segment of the program NOTIS-RG-<language>-<version>. Neither that load file nor NOTIS-RG0 is on base8u, so no RG row yet. Whether RG1's word 2 and segment use are exactly as in DRAW1 is NOT VALIDATED (not disassembled).

**NOTIS-IR.** In boot 738 the first thing typed at IR: was "93". It gave "Ok{nt kommando", and the line was not cleared: every later entry was added to it ("93WHO-IS-ONSLUTEXIT..."), so SLUT and EXIT were never tried on a clean line. IR-MAIN-SW-G03's command table (word 274131B on) ends with "SLUT", and the program holds the text "EXIT NOTIS-IR". New row `tools/image/lane2-commands/NOTIS-IR3.cmds`: the NIR set-up, 93 at the type question, then SLUT as the first command. NOT VALIDATED that it ends the program; the row measures it.

## NOTIS-DRAW installed by its own load file on sintranx m38 (run sx/tr55, 2026-12-28)

Same steps as row NOTIS-DRAW4, on a copy of the test root. SYSTEM types `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,`, then LIST-REENTRANT, NOTIS-DRAW-B, ESCAPE, WHO-IS-ON.

**The load file runs to its end with no stop.**
- RT-LOADER answers "SEGMENT NAME NOT DEFINED" for NDR0B and "CLEARING "REENTRANT-SUBSYSTEM" SEGMENT? Y" for NDR1B-NDR3B.
- DUMP-PROGRAM-REENTRANT and the three LOAD-REENTRANT-SEGMENT lines give no message.
- LIST-REENTRANT ends with "0B 1B 134B NOTIS-DRAW-B".

**NOTIS-DRAW-B starts.**
- It prints "DRAW: Initializing", then the header "ND-211016 B04 NOTIS-DRAW" and the menu bar "DRAW: Draw Library Manipulate Pen Font Archive View Services NOTI...".
- The first MON 323B now gets segment 134B (list 134B, 0, 100B, 117B, 61B), not 0.
- The 34B/33B/27B/323B loop is gone: 1123 calls, mostly 22B, 162B and 323B.
- At the end it waits for input in MON 310B. ESCAPE did not give @ (not compared, M129).

No stop by name, so nothing to send to another lane. Real boot 762 (NOTIS-DRAW4) will show whether real does the same.

## NOTIS rows in the 253 set that are segments, not programs (2026-12-28)

**How the list was made:**
- Every NOTIS row of round 81 (`~/ts62-work/rows-r81-1.tsv` and `-2.tsv`, 51 NOTIS rows) was checked against every `LOAD-REENTRANT-SEGMENT (user)name` line in the :MODE and :COM files of the test root (parity bit taken off).
- Only :PROG rows were checked, so the BPUN rows are not in this list.
- A row is listed when its file name begins with a name a load file loads that way.
- All of these also begin with the same multi-segment start code as DRAW1-B04 (words 124012 124057 0 124114).
- The dumped main programs begin with that start code too, so the start code alone does not mark a segment. The load-file line does.

| Row | Loaded by |
|---|---|
| BG-PR1-EN-C04, BG-PR2-EN-C04, BG-PR3-EN-C04, BG-UI1-EN-C04, BG-UI2-EN-C04 | NOTIS/BG-100-DUMP-C:MODE |
| DS-SEG1-D04, DS-SEG2-D04, BA-SEG1-D04 | NOTIS/DS-LOAD-SW-D04:MODE |
| IR-START-SW-G03, IR-EDIT-SW-G03, IR-SERO-SW-G03, IR-DB-SW-G03 | NOTIS/IR-100-DUMP-G:MODE |
| WP-CMD-N09, WP-IO-N09, WP-SPOL-N09, WP-EDITOR-N09, WP-RES-N09, TF-UTIL-N09 | NOTIS/WP-100-DUMP-N:MODE |
| DRAW1-B04, DRAW2-B04, DRAW3-B04 | NOTIS/DUMP-DRAW-B-100:MODE |
| NCALC-S2-SW-D03 | NOTIS/NCALC-DMP-SW-D03:MODE |
| ID-UTIL-B04N | NOTIS/ID-LOAD-SW-B06:MODE |

That is 23 :PROG rows, all :PROG. NOTIS-RG1-EN-B is not a row of the 253 set, as the core lane found.

**Not on the list** (start code, but no load-file line names them as a segment), with what each is, where read:
- BG-PR0-EN-C04, BG-UI0-EN-C04, DRAW0-B04, IR-MAIN-SW-G03, WP-MAIN-N09, TF-MAIN-N09, NOTIS-DS-SW-D04, DS-BACKUP-SW-D04, NOTIS-ID-B06N, WP-PRINT-N09 and NCALC-S1-SW-D03.
- DRAW0 and IR-MAIN are the dumped main programs (DUMP-PROGRAM-REENTRANT in their load files).
- For the others I have not read which line uses them: NOT VALIDATED.

## The programs the 23 segments belong to, and their load files on sintranx m38 (2026-12-28)

All of the load files and all of the main programs are in the test root. Before any run, the test root's own SEGMENTS.JSON already lists every one of these programs as reentrant: NOTIS-DRAW-B on 134B too. The file is dated 2026-12-27 20:51, before my runs; my runs use copies.

| Load file (NOTIS user) | Programs it dumps reentrant (from the file) | Its segments in the 253 set |
|---|---|---|
| BG-100-DUMP-C:MODE | NOTIS-BG (BG-UI0-EN-C), BG-PROD-EN-C (BG-PR0-EN-C), BG-RAST-C | BG-PR1/PR2/PR3, BG-UI1/UI2 |
| DS-LOAD-SW-D04:MODE | NOTIS-DS (NOTIS-DS-SW-D04), DS-BACKUP (DS-BACKUP-SW-D04) | DS-SEG1, DS-SEG2, BA-SEG1 |
| IR-100-DUMP-G:MODE | NOTIS-IR-SW-G (IR-MAIN-SW-G), IR-SERVICE-, IR-UPDATE-, IR-SPADOK-SW-G | IR-START, IR-EDIT, IR-SERO, IR-DB |
| WP-100-DUMP-N:MODE | WP-PRINT (WP-PRINT-N), NOTIS-WP (WP-MAIN-N0), NOTIS-TF (TF-MAIN-N) | WP-CMD/IO/SPOL/EDITOR/RES, TF-UTIL |
| DUMP-DRAW-B-100:MODE | NOTIS-DRAW-B (DRAW0-B) | DRAW1/2/3 |
| NCALC-DMP-SW-D03:MODE | NOTIS-CALC-SW-D03 (NCALC-S1-SW-D03) | NCALC-S2 |
| ID-LOAD-SW-B06:MODE | NOTIS-ID (NOTIS-ID-B) | ID-UTIL-B04N |

**WP-100-DUMP-N on m38 (run sx/tr56).**
- The load file runs to its end with no stop.
- RT-LOADER answers "SEGMENT NAME NOT DEFINED" for TFMAINN (the first time), and "CLEARING "REENTRANT-SUBSYSTEM" SEGMENT? YES" for the others.
- LIST-REENTRANT then shows WP-PRINT 155B, NOTIS-WP 164B and NOTIS-TF 165B.
- NOTIS-WP then answers "You must log in via USER-ENVIRONMENT" and gives @ back. That is the known stop of WP (Q146), not a new one.

**IR-100-DUMP-G on m38 (runs sx/tr57 and tr58).**
- The load file runs to its end with no stop.
- LIST-REENTRANT shows NOTIS-IR-SW-G 172B, IR-SERVICE-SW-G 173B, IR-UPDATE-SW-G 174B and IR-SPADOK-SW-G 175B.
- NOTIS-IR-SW-G on the test root asks no terminal type. It prints its banner, "Formul{rsdatabasen finns inte" ("the form database does not exist"), and IR:.
- In tr57 I typed 93 at IR:. It gave "Ok{nt kommando", and the line kept it ("93SLUT..."), the same as real boot 738.
- In tr58 SLUT was the first command. It printed "EXIT NOTIS-IR" and gave @ back, then WHO-IS-ON answered. The MON calls at the end were 12B, 323B, 323B, 72B and 0B.
- So on sintranx SLUT on a clean line ends NOTIS-IR. Real boot 763 (NOTIS-IR3) will show whether real does the same.

No stop by name in any of these runs, so nothing to send to another lane.

## Q150, step 1: the User Environment log-in exchange decoded call by call (boot 737 against sintranx m37 run sx/sp10, 2026-12-28)

**My earlier reading was wrong, and so was the line given for Q150.** Earlier I said the profile server's XMSG answer differs at call #33 (1512B against 240B bytes). That came from my compare tool, which pairs each sintranx call with the next real call at the same P. The real trace mixes the calls of UE-LOGIN-C, UEXPS and the XMSG task, and its GRET lines carry no program, so the tool paired calls of different programs. Decoding the message bytes shows that XMSG is not where the two differ. The bytes are the `[GXFWRI]` and `[GXFREA]` lines in b737-emulator.err, against the read and write lines of the sintranx MON logs UE-LOGIN-C-...-T1-3 and UEXPS-...-RT-1.

**First exchange: UE-LOGIN-C's start, before any key is typed.**
- The request is 208 bytes "...*UEXPM...". It is the same, except byte 18 (real 08, sintranx 02) and bytes 22-23 (real 1A BE, sintranx 0D 4B; the time from MON 11B).
- The profile server's reply is 842 bytes, and all 842 bytes are the same.
- The message numbers and port numbers differ only in their values: message 161616B against 161610B, port 12B against 2.
- Calls #38-#213 of UE-LOGIN-C then match real. The only differences are the clock text in the screen header ("15:30:9..." against "15:26:20...").

**Second exchange: after SYSTEM is typed.**
- The request is 208 bytes with "SYSTEM". It is the same, except the time bytes.
- **The reply differs.** Real gives 160 bytes: 00 00 00 9C 01 02 00 00 F6 90... Sintranx gives 16 bytes: 00 00 00 0C 01 02 00 15 F6 00 F5 00 F4 00 F3 00. The status word is 0 on real and 25B on sintranx.
- UE-LOGIN-C then prints "Beg{rt huvudanv{ndaromr}de finns inte" (sintranx call #574).

**Where the reply is made: inside UEXPS, from a MON call answer, not in XMSG.**
- UEXPS's calls from reading the request to writing the reply are the same on both sides in order and registers: 11B, 113B, 76B/117B reads, 76B/120B writes, 312B/327B.
- Then comes **MON 44B GetUserEntry** at 146226B, with A=037244B D=1 and the name "SYSTEM'" at 037357B.
- **Real:** skip return (the entry is given).
- **sintranx:** P+1, A=25B (error 25B).
- UEXPS then writes its 16-byte reply with status 25B. Real reads and writes more files after the 44B, then writes the 160-byte reply.
- **So the first difference is MON 44B, answered in ndmonlib** (`src/handlers/mon_44B_GetUserEntry.c`, ndmonlib 8af9156e). It sits in no XMSG repository.

**Why the handler gives 25B (code read):**
- It gives 025B when `mon_session()->user` is neither "SYSTEM" nor the user asked for (line `MON_ERR_NOT_AUTHORIZED`).
- For user "RT" it stops by name instead ("GetUserEntry (44B) by user RT was not measured"). It did not stop, so for this RT program the session user was neither RT nor SYSTEM.
- Which user it was is NOT VALIDATED. The MON log header says "user RT". The handler reads `mon_session()`, which may be another session than the one the log names.
- The call's YAML (`metadata/calls/44B_GetUserEntry.yaml`, from the manual) says: "Only user RT and user SYSTEM may read the user entries of other users." UEXPS is an RT program (`RT UEXPS`), so on real SINTRAN it may read SYSTEM's entry, and it did (boot 737).

**Byte 18 of the first request (real 08, sintranx 02):** a second, smaller difference. What it is is NOT VALIDATED. In the second request both sides have 0D there. In the third sintranx has 0C and real has none, because real has no third request.

**Plan for the fix (no build yet; ndmonlib only):**
1. Measure on lane 2, from an RT program (an RT-loaded probe, started as UEXPS is): MON 44B for SYSTEM's entry, for another user's, and for an unknown name. Read the A it returns and the 64 bytes. Also read which user the program counts as (MON 241B NewUser shows the user type).
2. In ndmonlib, find which session an RT program's MON calls see in sintranx (`mon_session()` while `rt_program` is set). Then decide which session UEXPS is: the RT program itself, or the terminal that started it. Read this in the code first, then check it with the probe.
3. Give 44B the measured answer for RT programs, with a test that fails first (an RT program reads SYSTEM's entry: skip, 64 bytes). Then move the pins up the chain (ndmonlib -> nd500x -> nd100x -> sintranx).
4. Then run UEHL1 again on the new sintranx and decode the second exchange again. If the reply is still not the 160 bytes, the next difference is read from there.

No XMSG code changes, so Ronny's opening for XMSG is not needed for this step.

## Q150, step 2: which session and user an RT program's MON calls see (code read, 2026-12-28)

Read in sintranx 2487429 (m38) and ndmonlib 8af9156e.

**The session:**
- sintranx starts an RT program in `src/subsys/nd100/nd100.c` (the RT start, around line 905).
- It gives the program its own MonSession `j->mon`: `mon_session_init(&j->mon)`, then `j->mon.rt_program = p`, and `j->mon.console` is its device-1 writer.
- The program's calls are served with that session (`mon_session_serve`), so `mon_session()` in a handler is the RT program's own session, not the terminal that typed `RT UEXPS`.

**The user:**
- `mon_session_init` (ndmonlib `src/support/mon_session.c` line 293) clears the session and sets `s->user` to "GUEST".
- Nothing in nd100.c sets `j->mon.user` afterwards: only `rt_program` and `console` are set.
- So an RT program's MON calls see user "GUEST".
- The "RT" in the MON log header and the task list is only a label. nd100.c sets `.user = "RT"` in the SxProgramWhere it gives to the task list, with the comment that the user SINTRAN III gives an RT program was not measured.

**What this does in 44B:**
- `mon_44B_GetUserEntry.c` checks `strcmp(mon_session()->user, "RT")`. With "GUEST" that is false, so its stop by name for RT does not fire.
- The next check, user neither SYSTEM nor the user asked for, gives 025B.
- That is the P+1 A=25B UEXPS got. It is the cause: the RT program runs as "GUEST", where on real it counts as RT (or as whatever the probe shows).

**Other handlers that read `mon_session()->user`** also see "GUEST" for every RT program. Handlers that check `rt_program != NULL` are not affected. Listing every handler that reads the user is a separate job, not done here; which of them an RT program reaches is NOT VALIDATED.

**For the fix (after RT44):** two ways, and the probe decides which.
- (a) Give an RT program's session the user SINTRAN gives it. That is in sintranx's nd100.c, or in ndmonlib if a helper is added. It would fix every handler at once.
- (b) Change only 44B to check `rt_program != NULL`.

(a) is the mechanism; (b) would be a fix for one call only. Which repository: (a) is sintranx, whose RT start sets the session (plus ndmonlib if the user name comes from a helper); (b) is ndmonlib.

## Q150: every place in ndmonlib that reads the session user, and which an RT program reaches (code read, ndmonlib 8af9156e, 2026-12-28)

**Method:**
- Every line in `src/handlers/*.c` and `src/support/*.c` that reads `mon_session()->user`, `s->user`, `session->user`, or `mon_config_get_current_user()` (that is `mon_session()->user`, mon_config.c line 65). Comment lines are left out.
- Each line is named by its function. 31 files have such lines.
- What RT programs reach: every MON log of an RT program (file name `...-RT-<n>.LOG`) under ~/ts62-work (all round folders, mon-logs, -r75 to -r77), ~/app-keep, ~/sintranx-test and ~/notis-lane.
- **The rounds hold no RT-program log at all**, because every round row starts its program at a terminal. The only RT-program logs are the 6 UEXPS logs of my UE runs (sx/sue*, sp10, sp11).

**What UEXPS calls** (from those 6 logs): 2B, 11B, 33B, 34B, 41B, 43B, 44B, 50B, 62B, 73B, 76B, 104B, 113B, 117B, 120B, 143B, 151B, 200B, 220B, 262B, 312B and 327B.

**Handlers that read the user, and what an RT program gets today (user "GUEST"):**

| Handler (function, line) | What it does with the user | RT program |
|---|---|---|
| 44B GetUserEntry (mon_work_44B, 111, 115) | "RT" stops by name; not SYSTEM and not the user asked for gives 025B | **reached by UEXPS**: 025B, the Q150 cause |
| 143B ExecutionInfo (96) | reads the user, but takes an RT-program path first (A 3, comment: UEXPS on m10) | reached, already handles `rt_program` |
| 200B XMSGFunction (777, XFPRV) | `rt_program == NULL && user != SYSTEM` refuses the privilege | reached; RT programs already pass by `rt_program` |
| 220B DirectOpen (64) | uses `rt->started_by` for an RT program, the user otherwise | reached; already by `rt_program` |
| 327B FileSystemFunction (full_name_of, 56) | the owner of a file with no owner on the host path: the current user | reached by UEXPS; "GUEST" would be given if the owner is empty (NOT VALIDATED that it happens) |
| 125B, 133B, 17B (set_other), 241B, 255B, 256B, 257B, 315B, 331B, 343B, 421B, 54B, 56B, 57B | rights, names, the user type (241B gives RT 1 by `user == "RT"`) | not in any RT-program log |

**Support routines that read the user** (reached through file and command calls):
- **mon_file_table.c:** `file_contiguous` (2737, 2835, 2890). File rights at open: an RT program already opens as "RT", from probes MONDA/MONDB (line 2890: `rt_program != NULL ? "RT" : user`).
- `current_user_upper` (5631) and its 9 callers (delete, rename and create checks, from 5673 on); `rename_empty_name`, `mon_file_set_temporary_new`, `mon_file_create_empty`, `file_is_open`, `mon_session_logout`.
- **mon_path.c:** `check_name` (597, the "(:)" name takes the current user) and `is_remote_name` (296).
- **Also read the user:** mon_command.c and mon_command_line.c (the commands: friends, termination handling, batch, RT, HOLD and more), mon_batch.c, mon_dump.c, mon_password.c, mon_parity.c, mon_terminal_state.c and mon_terminal_types.c. These serve typed commands and 317B ExecuteCommand. Whether an RT program reaches them is NOT VALIDATED (no RT-program log calls 317B).

**What this means for change (a)** (give an RT program's session the user SINTRAN gives it):
- The file layer already acts as user "RT" for RT programs, measured with MONDA/MONDB. That is evidence that SINTRAN III treats an RT program as user RT. RT44 (boot 764) will show it for 44B and 214B.
- If the session user becomes "RT", 44B's own "RT" check would stop by name until RT44's answer replaces it. 241B would give user type 1.
- 143B, 200B and 220B already decide by `rt_program`, so they would not change.
- `current_user_upper`, `check_name` and 327B's `full_name_of` would use "RT" instead of "GUEST". No RT-program log shows them reached today, except 327B in UEXPS.
- No round row changes, because no round row runs an RT program. Only the UE rows (UEXPS) and the RT probes do.

**The 327B point, checked (2026-12-28).** In ndmonlib, `full_name_of` is called only for 327B function 3 (file name), at lines 175 and 300 of `mon_327B_FileSystemFunction.c`. On the ND-100 the function is in T (the handler's own comment, and `a->FuncCode`). In all 6 UEXPS logs every 327B has T=1 (function 1, WRBIX, write back the index blocks), on files 100B and 101B with D 0 or 177777B: 96 calls, no other function. So UEXPS never reaches `full_name_of` or its user fallback. Change (a) does not touch what UEXPS gets from 327B.

## RT44 on real SINTRAN (boot 767, 2026-12-28): what an RT program gets from 44B and 214B

Read myself in `~/mlow-keep/b767-transcript.txt` lines 137-140, and in the GMON/GRET lines of b767-emulator.err (14213-14628). The probe was an RT program started with RT RT44 by SYSTEM; the assembly gave 0 diagnostics.

| Case | Call | Real answer | Buffer (first 8 words) |
|---|---|---|---|
| A | 44B "SYSTEM'" | skip, A 163B (as loaded), D T X as loaded | 100402 051531 051524 042515 023400 0 0 0 (SYSTEM's entry) |
| B | 44B "RT'" | skip, A as loaded | 100401 051124 023400 0 0 0 0 0 (RT's entry) |
| C | 44B "NOSUCH'" | P+1, A 047B | untouched (052525) |
| U | 214B GetUserName, T 0 A 0 | P+1, A 250B | untouched (052525) |

**What this says:**
- An RT program may read the entry of SYSTEM and of another user (RT), as the manual says.
- An unknown name gives 047B, as for any user.
- 214B with T 0 A 0 gives P+1 A 250B to the RT program. **That says nothing about RT programs (corrected 2026-12-28):** the same call gave the same P+1 A=250B in boot 748, b748-emulator.err lines 10403-10404 and 11189-11190, which I read myself, from a program at a terminal. MON low says it was SYSTEM's terminal; I have not checked whose. 214B with A 0 reads a user at a directory/user index, not "the user logged in" (MON low's reading; NOT VALIDATED by me in the manual). So RT44 does not show that an RT program has no logged-in user. My first version of this line said it did; that was wrong.
- What 250B means by name is NOT VALIDATED (not read).

**The cases for the build** (each a test that fails first, from an RT program's session):
1. 44B "SYSTEM'": skip, A D T X as loaded, SYSTEM's 64-byte entry.
2. 44B "RT'": skip, RT's entry.
3. 44B "NOSUCH'": P+1 A 047B, the buffer untouched.
4. UEHL1 again afterwards: UEXPS's 44B for "SYSTEM'" takes the skip, and its second reply is the 160-byte one with status 0.

(214B is not a case: its answer is the same for a terminal program, see above.) The build, as the coordinator decided: one rights helper that gives an RT session the rights of user RT, used by 44B and the file layer.

## Boots 762 (NOTIS-DRAW4) and 763 (NOTIS-IR3), 2026-12-28

Files on lane 2: WSL `~/mlow-keep/b762-*` and `~/mlow-keep/b763-*`.

**762 says nothing about DRAW - my row was wrong.** Its header said the DRAW files were already on base8u. They are not:
`b762-files-before.txt` lists user NOTIS with no files, and the run put only `NOTIS/DRAW1-B04:PROG` (`b762-images.txt`).
So `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,` answered `NO SUCH FILE NAME` (in `b762-session.log`; the transcript shows only
`@`), LIST-REENTRANT showed only CAT-CAT5-B, NC-A and BACKUP-SYSTEM-I, and `NOTIS-DRAW-B` gave `NO SUCH FILE NAME`. The row
header now names all five files to put (DRAW0-B04..DRAW3-B04:PROG and DUMP-DRAW-B-100:MODE, from the sintranx test root's
NOTIS folder, with md5). The row has to be run again before the compare with sx/tr55 can be made.

**763 matches sx/tr58.** Real: after the terminal type question (93 typed) the screen shows `NOTIS-IR-100 - Ver. G03 -
1987-11-01`, `SLUT` gives `IR:EXIT NOTIS-IR` and `@`; WHO-IS-ON before and after shows only SYSTEM (1, 670). sx tr58: the same
banner and `IR:EXIT NOTIS-IR`, `@`. The one change is the set-up, already known: the sx test root has a terminal type set, so
sx does not ask the type question.

## Boot 781 (NOTIS-DRAW4 with the five files) against sx/tr55, 2026-12-28

Files on lane 2: WSL `~/mlow-keep/b781-*`. Checked myself: `b781-images.txt` lists all five files with md5 f908b965,
44407c74, 317c74d6, e9403284, 85257c03, and `b781-files-after.txt` shows them as (NOTIS)DRAW0-B04..DRAW3-B04:PROG and
(NOTIS)DUMP-DRAW-B-100:MODE.

**First difference: the `@MODE` line itself.** Same input on both, `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,` as user SYSTEM.
- Real (`b781-session.log`, `b781-transcript.txt`): one empty line, then `@`. No line of the load file is shown, no error.
  LIST-REENTRANT then shows only CAT-CAT5-B, NC-A, BACKUP-SYSTEM-I; `NOTIS-DRAW-B` gives `NO SUCH FILE NAME`.
- sx tr55 (`~/notis-lane/sx/tr55/transcript.txt` line 16 on): the load file's lines are shown one by one (the `@ ====`
  header, `@SCHEDULE 503B`, `@DELETE-REENTRANT NOTIS-DRAW-B`, `@RT-LOADER`, `REAL TIME LOADER, SINTRAN III VSX - L`, ...),
  and NOTIS-DRAW-B is made and starts.

So on real SINTRAN this MODE line did not run the file's commands; on sx it did. Why real did nothing is NOT VALIDATED.
Not yet read: which MON calls the real @MODE made (the MON trace `b781-emulator.err` mixes all programs and has no line
marking where @MODE starts), and whether real treats the empty fields `,,,,,` or the parity bits of the file
(the file has bit 7 set on its bytes) differently. Next step: a row that runs `@MODE (NOTIS)DUMP-DRAW-B-100:MODE` with
no extra fields, and one with `,TERMINAL`, to see which form real accepts.

### Why real did nothing at @MODE (read in boot 781's trace; replaces the guesses above)

- **The MON trace, decoded in order** (`b781-emulator.err` lines 9855-9976): after the LIST-BATCH-PROCESS prompt, the
  characters `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,` and CR come in one by one by MON 1B; MON 2B sends `\r\n\r\n@`; then
  MON 4B, 3B and 1B wait for the next line. There is no MON 50B (file open), no read and no error message between the CR
  and the next `@`. The real command processor did not act on the line at all.
- **Why:** the row typed `@MODE` at the `@` prompt, so the line is `@@MODE ...` (that is what the session log shows). ND's
  install descriptions (NDInsight `Installation\Installation-Description\ND-210938-3-EN.md` and `ND-211033-3-EN.md`) say a
  line with `"@@"` in columns 1 and 2 is commented out. Boot 737 typed `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,` the
  same way, and its session log also shows nothing after it. Other lane-2 rows type `MODE ...` with no `@`, and those
  ran.
- **So the first difference is in sintranx, not in NOTIS:** sx tr55 took the typed `@@MODE ...` line and ran the mode
  file. Real SINTRAN treats it as a comment line. NOT VALIDATED until NOTIS-DRAW5 has run: that this rule applies to a
  line typed at the terminal and not only to lines inside a mode file.
- **The file's bytes:** `DUMP-DRAW-B-100:MODE` has bit 7 set on 703 of 1113 bytes. It is even parity (`@` = 300, CR = 215,
  LF = 012). It starts `300 240 275 275 ...` (`@ ===`).
- **The five empty fields:** I have not read the MODE command's code in S3CP; I found no S3CP source on this machine.
  The file's own header gives `@MODE (PACK-ONE:NOTIS)DUMP-DRAW-B-100:MODE,,,,,` as the form to use, and sx ran it with
  the fields. The row below therefore tests the `@` and not the commas.
- **Prediction for NOTIS-DRAW5:** `@MODE` lines print nothing and make no MON 50B. `MODE` lines run: the control file
  `NOTIS-CTL:MODE` (two even-parity lines, `@CC NOTIS-CTL LINE ONE` and `@WHO-IS-ON`) shows both and runs WHO-IS-ON, and
  the DRAW load file runs and makes NOTIS-DRAW-B.
- **Row:** `tools/image/lane2-commands/NOTIS-DRAW5.cmds`. The control file is WSL `~/notis-lane/files/NOTIS-CTL.MODE`,
  md5 b2bc2ebf5e6530fa758b4fcfd42a04fb.

## UEHL1 on m39 (run sp12), 2026-12-28

Binary `/home/ronny/m39-sxpin/sintranx`, md5 a3ab0ad04ac23153c0e54278f06a7bbc (checked), ndmonlib 95aafe7c. Same items as
sp10, own root copy, port 5941. Files: WSL `~/notis-lane/sx/sp12/` (transcript, `monlog/`).

- **The 44B fix works.** UEXPS (RT program) call #665, MON 44B with `SYSTEM'`: `return skip (P+2)` and a 32-word entry
  written (`..SYSTEM'...`). Call #726 with `USER-ENVIRONMENT'`: skip and an entry. On m38 the first one gave P+1 A=25B.
- **The second exchange now matches real.** UE-LOGIN-C call #289: reply length X=240B = 160 bytes (real: 160 bytes; m38
  gave 16 bytes with status 25B). UE-LOGIN-C now gets past the user name/password screen to `Utför ...`.
- **New first difference: MON 320B.** UE-LOGIN-C call #313, MON 320B at P=107240 (return to 107241B) with A=022000 D=1
  T=0 X=022022 L=107232. sx: `[STOP] MON 320B from an ND-100 program is not built`.
  Real (boot 737, `~/mlow-keep/b737-emulator.err` lines 14848-14855, and again 14944-14951): `[GMON 320B] P=107241
  A=022000 D=000001 T=000000 X=022022 B=022147 L=107232`, then `[GRET 320B] P+1 A=022000 D=000001 T=000000 X=022022`.
  Real makes the call twice, and after it UE-LOGIN-C goes on with MON 321B (A=7 D=14B, skip) and 321B (A=3, skip).
  What 320B reads or writes in memory is not in the real trace (the trace has registers only). The same registers on
  both sides show the input is the same.
- **Not compared:** the typed `LIST-REENTRANT` after the profile server's "press any key" lost its first letter (the key
  press used the L), the same as in sp10. That is the row's own timing, not a difference.

## Boot 788 (NOTIS-DRAW5), 2026-12-28

Files: WSL `~/mlow-keep/b788-*`. All six inputs on the pack with the md5s of the row (`b788-images.txt`).

| Step | Typed | Real | Prediction |
|---|---|---|---|
| 1 | `@MODE (NOTIS)NOTIS-CTL:MODE` | empty line, `@` | held |
| 2 | `MODE (NOTIS)NOTIS-CTL:MODE` | asks `OUTPUT FILE:`; the row's next line was typed into that question, so the control file's lines never showed | wrong: without the commas MODE asks for its output file |
| 3 | `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,` | empty line, `@` | held |
| 4 | `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,` | the load file runs, line by line, the same as sx tr55 up to and including `@DUMP-PROGRAM-REENTRANT NOTIS-DRAW-B (NOTIS)DRAW0-B NDR0B`; then nothing for 300 s (`[ROW 5: prompt not back, recovered]`) | held up to the dump line; NOTIS-DRAW-B was not made |

So: **a typed line starting with `@` is a comment on real** (steps 1 and 3, no MON call after the CR, as in 781). The
commas are needed: they answer MODE's own questions (step 2).

**New first difference, inside the load file: DUMP-PROGRAM-REENTRANT of DRAW0-B.** The MON trace
(`b788-emulator.err`), in order, after the dump line goes out: MON 50B opens `(NOTIS)DRAW0-B` (line 14724, `P=045136
A=011746`, skip, A=103B, the file number), 76B (skip), two 43B (skip), then MON 117B reads from file 102B:
- line 14740: `[GMON 117B] P=043064 A=001134 D=064744 T=000102 X=000007`, returned at 14745 `P+1 A=000000`;
- line 14746: `[GMON 117B] P=043064 A=001134 D=065754 T=000102 X=140000`. **This call never returns.** The trace
  has no `GRET 117B` after it, up to the end of the boot (the last 117B lines in the file are 14740-14746).
The runner got the prompt back by its recovery step, after which LIST-REENTRANT shows no NOTIS-DRAW-B, and the three
LOAD-REENTRANT-SEGMENT lines never ran. On sx tr55 the dump line came back at once and the three segment loads followed.

What the second 117B asks for (the meaning of D and X here) I have not read in the manual; NOT VALIDATED. Whether this
hang is real SINTRAN behaviour or an nd100x defect on lane 2 is not known: the real record is itself an emulator.

### The unreturned 117B in boot 788, read closer (2026-12-28)

- **What the registers mean.** `ndmonlib/metadata/calls/117B_ReadFromFile.yaml` (mac example): on the ND-100 MON 117B
  takes **A = the address of a 5-word parameter list** (file number, return flag, buffer, block number, count in words).
  So in `[GMON 117B] P=043064 A=001134 D=065754 T=000102 X=140000`, X=140000 is NOT a word count or a parameter; the
  list is at 001134 in that program's memory, and the trace does not show memory. Both 117B calls use the same list
  address 001134; the first (X=7) returned P+1 A=0 (no error). I have not read the L07 carve for 117B.
- **The machine was not quiet, and it was not a 300 s cut-off.** Read in order after line 14746
  (`b788-emulator.err`): about 96 MON 131B from P=007775 and two MON 11B (clock), then the command processor goes on by
  itself: 122B, 122B, 164B, 123B (lines 14867-14874), prints CR LF, closes files with three 43B (14879-14891), MON 200B,
  prints `CR LF @` and waits for input with 4B/3B (14900). There is no MON 1B (no typed key) between the 117B and that
  `@`. So the MODE run ended on its own right after the dump line: no error text, no `GRET 117B`, and the three
  LOAD-REENTRANT-SEGMENT lines never read. The runner's "prompt not back, recovered" came after that `@` was already
  on the screen (transcript line 143 before 144), so it is about the runner's prompt pattern, not the machine.
- **sx tr55 has no matching call.** sx does DUMP-PROGRAM-REENTRANT in its own code: `run.log` lines 46-50 open
  `(NOTIS)DRAW0-B` (resolved to DRAW0-B04.PROG, file 66) and close it; no guest 117B is made, so there is no answer to
  compare.
- **So the difference is:** real DUMP-PROGRAM-REENTRANT of DRAW0-B04 (114 pages) ends silently after its second 117B and
  the mode file is closed early; sx makes NOTIS-DRAW-B and goes on to the segment loads. Why real stops (an error the
  dump does not print, a MODE abort, or an nd100x defect on lane 2) is NOT VALIDATED.
- **Prediction (NOT VALIDATED):** the second 117B asks for a long direct transfer of DRAW0's program part, and its
  error code in A ends the dump and the MODE file. A row with a debugger stop at the 117B return (P=043065/043066 of the
  program at B=000255) would show A, and reading the 5 words at 001134 would show file, buffer, block and count.
- **Proposed row NOTIS-DRAW6** (for MON low to set up the debugger part): as DRAW5 step 4 only
  (`MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,`), then `LIST-REENTRANT` and the error log listing; debugger stops at the
  117B call P=043064 (read the 5 words at A=001134 in that program's page table) and at its return P=043065 and 043066
  (read A); also run once without the debugger and type `DUMP-PROGRAM-REENTRANT NOTIS-DRAW-B (NOTIS)DRAW0-B NDR0B`
  by hand, to see whether SINTRAN prints an error when it is not inside a MODE file.

### NOTIS-DRAW6 prediction (from the L07 carve, 2026-12-28)

Carve folder: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/`.

- **117B's own error returns** (`mon-analysis/117B-ReadFromFile/README.md`): the worker checks its arguments and loads
  an error number with `SAA` (132B, 126B, 125B, 133B) and leaves through the common exit 102476; a bad block gives
  57B; error 2, 3 and 31B are also loaded as literals. Which of these can come after a first good block is not in the
  carve (it says the error meanings are inferred). So the carve does not say why the second read fails.
- **DUMP-PROGRAM-REENTRANT** (`command-processor/REENTRANT-TABLE.md`): S3CP 046110 DPREE, kind 1. It calls through
  046547 (word 071344) for the segment, start and restart, then writes the record and ends with MON 164 (save segment)
  at 046511. Its error texts include "ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT" (kind 0, 046533).
- **What boot 788 shows, matched to the carve (P values read in the trace, meaning from the carve):** after the
  unreturned 117B, the two MON 43B closes are at **P=050064 and P=050072**, inside the routine **050040-050116 that
  aborts a mode job** (`command-processor/ITEM4-MODE.md` section 4: "if B-103 == 2: CRLF; B-103 := 0; CLOSE and zero
  [B-146][26] and [[B-146]+12][23]; then every outer level"). The CRLF before them is in the trace too (MON 2B between lines 14874 and 14879).
  The normal end of a mode file is a different routine (042470-042543). So **the MODE job was aborted, not ended**, and
  the abort prints only CRLF. This is read from P addresses; that this routine is reached through the resident 015772
  is [inferred] in the carve.
- **Prediction for DRAW6 (NOT VALIDATED):**
  1. step 1 (MODE line): two stops at 043064; the second 117B request (5 words at 001134) asks for the next part of
     DRAW0's file; its return stop (043065/043066) does not come, or comes with an error number in A, and the MODE job
     then ends through 050040 with only CRLF, as in 788;
  2. step 2 (the dump typed by hand, not in a mode job): section 4's other branch (050117: MON 13, MON 14 and
     messages) is taken, so this time an error text is printed. Which text is [not known].

## sue17: every UE-AUTOMATIC-LOGIN form on sintranx m39, against boot 691 (2026-12-28)

Binary `/home/ronny/m39-sxpin/sintranx`, md5 a3ab0ad04ac23153c0e54278f06a7bbc. Same steps as sue16 (`notis-ue-forms.sh`),
own root copy, port 5941. Files: WSL `~/notis-lane/sx/sue17/`, screen in `~/notis-lane/sx/sue17.out`.

The profile server started ("UE P.server is started"). Every form gave the same answer as on m37 (sue16):

| Form | Real (boot 691) | m39 (sue17) | Same? |
|---|---|---|---|
| N,1,39 | @, UE log-in at ESC | "not done: ... with other than two parameters (one terminal) is not built" | **no, first difference** |
| N,0,39 | @ | @ | yes |
| Y,1 | @, UE log-in at ESC | "not done: ... only Y 0 (all terminals, off) is built" | no |
| Y,0 | @ | @ | yes |
| N,2,39 | ILLEGAL PARAMETER | ILLEGAL PARAMETER | yes |
| no parameters | three questions, then @ | the same three questions; with N,1,39 it stops as N,1,39 does | questions yes, answer no |
| N,1,0 | @ | stops as N,1,39 | no |

**First difference: UE-AUTOMATIC-LOGIN N,1,39** (turning automatic UE log-in ON for one terminal). The stop text comes
from ndmonlib `src/support/mon_command_line.c` (found by its text). So the owner is ndmonlib's command-line code (the
MON lanes / core for the pin), and the open question is Q146 (the ON forms), which is still open. The m39 changes
(44B rights, LOAD-REENTRANT-SEGMENT questions) did not change any form.

## NOTIS-RG1-EN-B on m39 (run sx/tr60) against boot 746, and the first NOTIS program with no real record (2026-12-28)

**RG1 on m39** (md5 a3ab0ad0 checked; root: a copy of the test root with NOTIS/NOTIS-RG1-EN-B:PROG added from my floppy
copy `~/notis-lane/fl/rg-b00/img`, md5 9b0d87dc, file md5 150005ce as boot 746's). `notis-cmp2.py` SEQ=1 against
`~/mlow-keep/b746-emulator.err`: sintranx calls #3-#2395 match real in order. #1-#2 differ only in the registers left
over from before the start (the known start-up difference). #2396 is the real trace's last MON call (323B at 000304B),
whose return the real trace does not hold because the run ended there. sx goes on with #2397 (34B), which real did not
record. So **RG1 still matches boot 746 up to the end of the real record**, the same as on m38. The screen is the same
as before: nothing printed. Files: WSL `~/notis-lane/sx/tr60/`.

**NOTIS programs with no real record.** I searched every NOTIS :PROG file name in the test root against every lane-2
keep folder (transcripts, session logs, input lists) and every .cmds row. The names with no lane-2 record are
DS-BACKUP-SW-D04, IR-SPADOK-SW-G03, IR-UPDATE-SW-G03, NOTIS-DS-SW-D04, NOTIS-ID-B06N and WP-PRINT-N09.
- IR-SPADOK and IR-UPDATE are segments of NOTIS-IR, loaded in the real NOTIS-IR runs.
- NOTIS-ID-B06N has the SIX rows, and WP-PRINT-N09 has lane 7's MLC74-S06.
- Of the rest, the first on this page is **NOTIS-DS-SW-D04** (line 52). Only its Norwegian sibling NOTIS-DS-NO-D04 has
  run on lane 2 (row PRODS).

New row: `tools/image/lane2-commands/NOTIS-DSSW1.cmds`. It starts the file as SYSTEM, then makes it reentrant the PRODS
way and starts it again. File md5 24ea446afddac828e795408960011c43.

## NOTIS-DS-SW-D04 on m39 (runs sx/tr61, sx/tr62), before its real record (NOTIS-DSSW1, boot 796) (2026-12-28)

m39 md5 a3ab0ad0 (checked), a private copy of the shared test root, port 5941. **Guide only:** the real record so far
is of the Norwegian sibling NOTIS-DS-NO-D04, a different file
(`reentrant-segments-over-another-2026-12-09.md` section 5: "Error occured when trying to communicate with UE server:
16962"). The Swedish file's own real record comes with boot 796.

- **Started as a plain file** `(NOTIS)NOTIS-DS-SW-D04` (tr61 and tr62): "Error occured when trying to communicate with
  UE server: 16962", then `@`. That is the same text as the Norwegian sibling's line on real.
- **The load file's three lines** (tr62): both LOAD-REENTRANT-SEGMENT give "SEGMENT NAME ALREADY DEFINED" and "ERROR
  DETECTED BY RT-LOADER IN BUILDING SEGMENT"; DUMP-PROGRAM-REENTRANT NOTIS-DS gives "NAME ALREADY USED ON REENTRANT
  SUBSYSTEM". The shared test root already holds DS1D, DS2D and NOTIS-DS (LIST-REENTRANT: NOTIS-DS on 152B). On
  base8u in boot 796 the names are new, so these answers are not expected to match. This is a set-up difference, not
  a finding.
- **NOTIS-DS (the reentrant name already in the test root), and tr61's own NOTIS-DSSW on 216B:** the same UE server line.
- The two ESCAPEs after each start give `@` and `@`.

DS-BACKUP-SW-D04: row `tools/image/lane2-commands/NOTIS-DSBA1.cmds` (boot 797). Its load-file lines come from
DS-LOAD-SW-D04:MODE's "LOAD BA SECTION". NOTIS-DSSW1 was changed before it ran: it now loads DS1D and DS2D first, as
the load file does.

### Where "16962" comes from in tr61 (NOTIS-DS-SW-D04 on m39)

Read in order in `~/notis-lane/sx/tr61/monlog/NOTIS-DS-SW-D04-*.LOG.gz`. The program makes 262B, 50B (opens
`UE-ERMSG-EN-C`, skip, file 101B), 262B, then the XMSG exchange #25-#33:
- #28 writes a 45-word message (`.A.V..*UEXPM...USERNAMEAUTHORIZLANGUAGE`, so it is addressed to the UE profile server
  `*UEXPM`, asking for user name, authorization and language);
- #30 returns A=020251B X=132B (the same length as the message written);
- #31 returns A=2 D=126B X=177406B;
- #32 and #33 return P+1.
Then MON 323B (#34) and the OutByte calls that print the error line.

**16962 (041102B, 0x4242) is not in any register or memory word of this log** (searched for `041102B`; no match). So
it is not the plain answer of one MON call; the program makes it from something, and which data it uses is not in the
log. I cannot name the call yet. No profile server was started in tr61 (no `UE-FUNC-C START-PROFILE-MANAGER`, unlike
sp12), so `*UEXPM` had no owner. Whether that is why the exchange failed is NOT VALIDATED.

**The sibling's real record has no MON trace that I can find.** I searched every lane-2 keep folder for the error
text; the only hits are copies of the program file and segment files in the app lane's roots, not a transcript. So
the real side of this comparison has to wait for boot 796 (NOTIS-DSSW1, MON trace on). There, the same exchange
(#28-#33) can be read in the real trace: the GXFWRI/GXFREA lines give the message bytes, and the registers give the
returns.

### NOTIS-DS-SW-D04 with the UE profile server running (run sx/sp13, m39), against tr61

Root: the UE set-up root (rb8b copy plus the three b248 UE files, as sp12) with NOTIS-DS-SW-D04, DS-SEG1-D04 and
DS-SEG2-D04 added from the test root. Port 5941. Steps: as sp12 up to `UE-FUNC-C START-PROFILE-MANAGER` ("UE P.server
is started"), then the NOTIS-DSSW1 steps. Files: WSL `~/notis-lane/sx/sp13/`, screen `~/notis-lane/sx/sp13.out`.
- The plain-file start did not happen: the profile server's "press any key" took the `x` and the first letter of the
  next line, so `NOTIS)NOTIS-DS-SW-D04` gave NO SUCH FILE NAME. That is the row's timing, not a finding.
- The three load lines ran (this root had no DS1D/DS2D/NOTIS-DS yet). `NOTIS-DS` then printed
  **"You must be logged in thru User Environment to use NOTIS-DS."** instead of tr61's "Error occured when trying to
  communicate with UE server: 16962".

**The XMSG exchange, side by side (read only; no XMSG code looked at or changed):**

| Call | tr61 (no profile server) | sp13 (profile server running) |
|---|---|---|
| #28 write | 45 words to `*UEXPM`, `USERNAME AUTHORIZ LANGUAGE` | the same 45 words |
| next receive | #30: A=020251B X=132B (the length of its own message) | #30 waits (P+1, A=2 T=0); #33: A=020304B X=20B |
| status | #31: A=2 D=126B X=177406B | #34: A=0 D=14B X=402B |
| read | none | #35: 16 bytes `000000 000014 000402 016006 173000 172400 172000 171400` |
| line | 16962 line | "You must be logged in thru User Environment to use NOTIS-DS." |

So **16962 belongs to the case where nobody owns `*UEXPM`**: the program gets its own 90-byte message back, at once,
and prints the 16962 line. With a live server it gets a 16-byte reply and prints the "logged in thru User
Environment" line. This is a reading of the two logs; that real SINTRAN gives the same two outcomes is NOT VALIDATED.
The Norwegian sibling's 16962 line on real (row PRODS, no profile server started in that row) fits the first case.
Boot 796 also starts no profile server, so the prediction for it is the 16962 line.

**Parked with the XMSG work, NOT VALIDATED:** in tr61, when `*UEXPM` had no owner, NOTIS-DS's XMSG receive gave
back the program's own 90-byte message at once (#30 X=132B, then #31 A=2). What real XMSG answers to a send to an
unowned port is a question for the XMSG work (Ronny's), not for this lane now. Boot 796's trace will show what
real does in that case, as data for that work; nothing here changes XMSG code.

New row for the "server running" case on real: `tools/image/lane2-commands/NOTIS-DSSW2.cmds`. It uses the pack
wp1w-dsid-rg (as NOTIS-UEHL1 / boot 737), starts the profile server with UE-FUNC-C START-PROFILE-MANAGER, then runs
the DSSW1 steps. Prediction from sp13: "You must be logged in thru User Environment to use NOTIS-DS."

## The 15 NOTIS load-file rows (Q155): real records to compare against (2026-12-28)

**Round 81 has no such rows.** Its files (WSL `~/ts62-work/rows-r81-1.tsv`, `rows-r81-2.tsv`, `r81-note.txt`) hold the
253 rows of round 69, with about 50 NOTIS *files* started by name as user NOTIS (BG-PR1-EN-C04:PROG and so on), and no
row that runs a load file first. The 15 rows that run a NOTIS load file and then start its main program are new in
round 82, block 3 (`rows-r82-3.tsv`, 17 rows with RT DSDS and RT DSBS). Round 82 is still running: `res-r82-1.json` and
`res-r82-2.json` exist, and block 3 has no result file yet. So there is nothing to compare yet. Below is what each row
will be compared against when block 3 lands.

| Row (reentrant name) | Load file the row types first | Real record to compare with | Status of that record |
|---|---|---|---|
| NOTIS-BG, BG-PROD-EN-C, BG-RAST-C | BG-100-DUMP-C | boot 217 (the BG C04 install) | read on this page (m27 compare) |
| NOTIS-DS, DS-BACKUP | DS-LOAD-SW-D04 | boots 796 and 802 (NOTIS-DS), 797 (DS-BACKUP) | waiting; these rows type the load lines by hand, not the whole load file |
| NOTIS-IR-SW-G, IR-SERVICE-SW-G, IR-UPDATE-SW-G, IR-SPADOK-SW-G | IR-100-DUMP-G | boot 763 (NOTIS-IR G03 started, SLUT ends it); boot 738 | NOTIS-IR read; the other three were only loaded, never started as programs, on real |
| WP-PRINT, NOTIS-WP, NOTIS-TF | WP-100-DUMP-N | NOTIS-WP: lane-2 nwp8 (inside a UE session) and boot 737; NOTIS-TF: boot 469 | WP-PRINT has no real start record (lane 7's MLC74-S06 starts the file; I have not read whether it ran) |
| NOTIS-DRAW-B | DUMP-DRAW-B-100 | boot 788 | real aborts the load file after the DRAW0 dump; NOTIS-DRAW-B is never made (NOTIS-DRAW6, boot 791, measures why) |
| NOTIS-CALC-SW-D03 | NCALC-DMP-SW-D03 | boot 425 | read on this page |
| NOTIS-ID | ID-LOAD-SW-B06 | the SIX rows | not read by me |

**Known before block 3 lands:** NOTIS-DRAW-B cannot match, because real does not make it. The IR segments and
WP-PRINT have no real program start to compare with. NOTIS-WP needs a UE session on real, which a plain SYSTEM row does
not have.

## Round 82 (m39) NOTIS file rows against their real records (2026-12-28)

Source: WSL `~/ts62-work/res-r82-1.json` and `res-r82-2.json` as they stood at 19:30 (round 82 still running). The
rows started by name as user NOTIS that are in them so far: 25 of round 81's NOTIS rows. The rest (IR-*, TF-*, WP-*,
NCALC-*, DRAW*, BA-SEG1, NOTIS-BG, NOTIS-DS, NOTIS-ID, TF-LIB-COMPRESS) have no result yet. Screens are compared with
ESC codes taken out. The round types the name, then HELP, then ESCAPE; the ESCAPE outcome is not compared (M129).

| Row | m39 (round 82) | Real record | Same? / first difference, owner |
|---|---|---|---|
| DS-SUBSTITUTE | ESC: USER BREAK AT 24562B | n1: the same | SAME |
| ID-SETLNG-1-B03 | `Binary file (:D100):`, HELP gives `:PROG file name (:PROG):` | n3: the same two questions | SAME up to the questions (real n3 typed other keys after them) |
| ID-TSSERVER-B03, ID-USSERVER-B03 | NO ROUTINEERROR HANDLER, ERRETURN=000123B | n4, n5: the same | SAME |
| ID-SERVICE-B03 | version line, `ID-Service:`, "Error occurred, but no error message available due to User Environment error...", HELP `Command :`, ESC USER BREAK AT 2176B | `~/notis-lane/l2/n2c`: the same lines | SAME |
| BG-RAST-C04 | back at @ | n6: the same | SAME |
| DS-SUPPORT-D04 | "Unknown name (of server or system)", version line, the questions, ESC `>>> ESCAPE <<<`, EXIT NOTIS-DS Support | n8: the same | SAME |
| DS-DDSEG-D04:BPUN (LOAD-BINARY) | ERROR 24 AT 72235; PRIVILEGED INSTRUCTION | boot 686: ERROR 24 AT 72235; PRIVILEGED INSTRUCTION | SAME |
| DS-BDSEG-D04:BPUN (LOAD-BINARY) | ERROR 24 AT 17505; PRIVILEGED INSTRUCTION | none found (searched every lane-2 keep transcript) | no real record |
| DS-BSSEG-D04, DS-DSSEG-D04 :BPUN | print nothing (ESC: USER BREAK AT 101117B / 20537B) | boots 665/709/723/730 type DS-DDSEG only; none found for these two | no real record |
| BG-PR1, BG-PR2, BG-PR3, BG-UI1, BG-UI2, DS-SEG1, DS-SEG2, ID-UTIL-B04N | print nothing | boots 390-410, n9/n10/n14-n16: print nothing (segments, the 27B/323B/34B/33B loop) | SAME on screen (segments; not programs) |
| BG-UI0-EN-C04 | the BG menu bar, "No space in default directories" | done by the app lane (page start); not read by me | not compared by me |
| BG-PR0-EN-C04 | a short ESC sequence, then @ at HELP | set-up question open (Q59) | not compared |
| DS-SERVICE-D04 | "Unknown name (of server or system)", the version banner | first difference known: the XMSG 200B answer (Q150, XMSG parked) | XMSG work (parked) |
| DS-BACKUP-SW-D04 | "041102B: Unknown name (of server or system)", "Type one character to continue:" | none yet: NOTIS-DSBA1 (boot 797) | waiting |

**So far:** every row with a real record is SAME on m39 up to what real recorded, except DS-SERVICE-D04 (XMSG, parked).
No new first difference. Note: DS-BACKUP prints 041102B (16962), the same number as NOTIS-DS's "communicate with UE
server" line; whether it comes from the same unowned-port case is NOT VALIDATED (boot 797 will show).
