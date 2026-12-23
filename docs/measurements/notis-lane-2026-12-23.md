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
| DRAW0-B04 | n13, l2/r21, l2/r21t | Differs by set-up (question 59 on [the plan page](test-system-layout-2026-12-13.md), whether sintranx's TDV 2200 window has the graphics board fitted; until it is answered this is not a sintranx fault). The cause is the terminal, not a monitor call. With the segments loaded, lane 2 prints `SORRY! THIS IS NOT A TERMINAL WITH A GRAPHIC OPTION` and `Exit from NOTIS-DRAW`, on the console (terminal 1) and on terminal 39 (second terminal, after SET-AVAILABLE) alike. sintranx draws the NOTIS-DRAW menu. On terminal 39 the calls are the same through #78. #76 162B OutString sends the bytes `US ESC " 1 7 h` (words 017433B 021061B 033550B). #79 66B InBufferSpace answers skip with A=000076B on sintranx, and #80/#81 1B read 324B and 104B ("T", "D" with parity) that came back on sintranx's terminal. On lane 2 the call after 66B is 104B SuspendProgram, with no 1B in between; from that, lane 2's 66B found nothing waiting (its trace shows the registers going in only, so this is inferred). So sintranx's terminal answers the graphics query `ESC " 17 h` and lane 2's terminals do not. What a real TDV 2200 answers, with or without the graphic option, is NOT VALIDATED | coordinator (the terminal; core lane) |

**Open:**
- NOTIS-BG-SW-B02 must be run again for MON lane low's 50B fix (ndmonlib c5fb68e, committed 11:07). The
  `~/m2-sxpin` binary used here is from 10:29 and does not have it. The rerun waits for a new build there.
  The input is `APPBG`, an empty line, ESC, ESC, `LIST-FILES APPBG,TERMINAL`; the expected result is ILLEGAL
  CHARACTER IN PARAMETER (not yet run).
- NOTIS-DS-SW-D04 and the other programs that need the UE login are out of scope until the UE install runs on sintranx.
