# 006-S3FS: which not-reached words L07 SINTRAN executes (nd100x trace), 2026-12-21

Measurement only. Every "executed" below means **executed in this run**: a word not executed here is NOT proved to be data.

## What was run

- Disc: a copy of the nd100x repository's `SMD0.IMG` (SINTRAN L, the original image was not opened for writing; the
  copy was deleted afterwards). `ndtool --export-segment S3FS` on that image gives a file equal byte for byte to
  NDInsight `versions/L-VSX-500/segments/006-S3FS.bin` (108,544 bytes). (`SMD0-L.IMG` differs at byte 1783 and was not used.)
- Segment table entry (ndtool -v --segments): segment 006 S3FS, LOGAD 000413 = page table 4, logical page 013 (026000),
  53 pages, SEGFIL0 MADR 1355, flags 5OK.
- Emulator: nd100x 1.0.22 (git dfbd886-dirty, built 2026-12-19), `--pipe --boot=smd --trace`, driven by the nd100x
  repository's `tools/nd100x_expect.py`. The trace (stderr) went straight into an awk counter that kept, for every
  instruction fetch with P in 026000-177777, the triple (P, fetched word, interrupt level) and its count. No tool or
  text in nd-lang or nd100x was changed.
- Three boots, each: cold boot, ESC, log in as SYSTEM, then commands; about 220 million trace lines in all.
  - run 1: LIST-FILES (answer prompt only).
  - run 2: LIST-FILES, LIST-DIRECTORIES-ENTERED, LIST-USERS, CREATE-FILE (new, existing), COPY-FILE (a copy that
    worked, (SYSTEM)RTFIL:DATA to a new file; missing source; missing destination), FILE-STATISTICS, RENAME-FILE,
    SET-FILE-ACCESS, DELETE-FILE (worked; no such file; NOT DIRECTORY ACCESS), OPEN-FILE/CLOSE-FILE, error cases
    (NO SUCH FILE NAME, TOO LONG PARAMETER). Some answers went to the wrong question (the script sent the next
    command as the answer); the screen record shows each reply.
  - run 3: LIST-FILES of all 61 files to the terminal, CREATE-FILE "LF:SYMB", LIST-FILES with output to LF:SYMB
    (the command program writes a file), COPY-FILE with TERMINAL (NOT MASS STORAGE FILE), DELETE-FILE of an open file
    (FILE ALREADY OPEN), CREATE-FILE for a missing user (NO SUCH USER NAME IN MAIN DIRECTORY), too long name,
    ILLEGAL CHARACTER IN PARAMETER, NO SUCH FILE NAME cases, LIST-FILES (SYSTEM)SINTRAN to TERMINAL.
- Not done: a user program of its own opening, reading and writing a file through MON calls (only the command
  program's own file work was run).

## Word check

The trace line of nd100x prints P, the fetched word and the level, but NOT the page table (PCR). Page table 4 cannot
be read from the trace, and other segments use the same addresses (for example S3CP from 030000). So:

- a fetch counts as 006-S3FS only when the fetched word equals the 006-S3FS.bin word at that address;
- 8,829 addresses matched (3,372,043 fetches); 8,952 addresses were only fetched with other words (other segments);
  3,690 addresses were seen with both.
- All but 5 matching addresses ran on level 1. The 5 others (052142, 033607, 047313 on level 0; 037005 on level 3;
  055247 on level 12) are GUESS, NOT VALIDATED: another segment's word that happens to be equal. None of them is in a
  not-reached run.
- Risk that stays: a single word that matches by chance from another segment on level 1. In the table below most hits
  are long runs of consecutive matching words, where a chance match of every word is not credible; single-word hits
  (056250) are the weakest.

Files: `trace-executed.txt` = every matching address, octal, its fetch count over the three runs and its levels.

## Not-reached runs

`walk-not-reached.txt` holds 117 runs, 1,357 words (not 1,418). In these runs: **297 of 1,357 words in 20 of 117 runs
were executed in this run**. The other 1,060 words in 97 runs were not executed in this run (NOT proved to be data).

| run | words | name | executed words | fetches | executed addresses (first 12) |
|---|---|---|---|---|---|
| 027141-027142 | 2 | COMEN | 0 | 0 |  |
| 031016-031016 | 1 | SINBT | 0 | 0 |  |
| 031051-031053 | 3 | SOUTB | 2 | 11830 | 031052 031053 |
| 034042-034043 | 2 | LOCKQ | 0 | 0 |  |
| 034125-034125 | 1 | WRITQ | 0 | 0 |  |
| 034161-034161 | 1 | READQ | 0 | 0 |  |
| 035752-035763 | 10 | RBLOC | 0 | 0 |  |
| 037013-037015 | 3 | SSIZE | 0 | 0 |  |
| 037057-037057 | 1 | SSIZE | 0 | 0 |  |
| 037244-037247 | 4 | RSSPG | 0 | 0 |  |
| 037334-037354 | 17 | RSSPG | 0 | 0 |  |
| 037434-037540 | 69 | GSSIZ | 0 | 0 |  |
| 037654-037666 | 11 | RXDIR | 11 | 33 | 037654 037655 037656 037657 037660 037661 037662 037663 037664 037665 037666 |
| 037732-037743 | 10 | WXDIR | 9 | 27 | 037732 037733 037734 037735 037736 037737 037740 037741 037743 |
| 037746-037747 | 2 | WXDIR | 0 | 0 |  |
| 050432-050452 | 17 | RBFBL | 17 | 408 | 050432 050433 050434 050435 050436 050437 050440 050441 050442 050443 050444 050445 ... |
| 050521-050542 | 18 | WBFBL | 17 | 170 | 050521 050522 050523 050524 050525 050526 050527 050530 050531 050532 050533 050534 ... |
| 051333-051337 | 5 | RSPAG | 0 | 0 |  |
| 052064-052064 | 1 | RV2 | 0 | 0 |  |
| 052173-052277 | 69 | FINDX | 63 | 8832 | 052173 052174 052175 052176 052177 052200 052201 052202 052203 052204 052205 052206 ... |
| 052470-052477 | 8 | RV4 | 0 | 0 |  |
| 052530-052563 | 28 | WINDX | 21 | 42 | 052530 052531 052532 052533 052534 052535 052536 052537 052540 052541 052542 052543 ... |
| 052577-052621 | 19 | WINDX | 0 | 0 |  |
| 052627-052637 | 9 | WINDX | 8 | 32 | 052627 052630 052631 052632 052633 052634 052635 052636 |
| 053034-053045 | 10 | RV5 | 0 | 0 |  |
| 053134-053134 | 1 | TUSRT | 0 | 0 |  |
| 053331-053344 | 12 | RUSER | 12 | 2472 | 053331 053332 053333 053334 053335 053336 053337 053340 053341 053342 053343 053344 |
| 053453-053527 | 45 | WUSER | 0 | 0 |  |
| 055671-055704 | 12 | ROBJE | 12 | 20040 | 055671 055672 055673 055674 055675 055676 055677 055700 055701 055702 055703 055704 |
| 056046-056127 | 50 | WOBJE | 0 | 0 |  |
| 056133-056166 | 28 | WOBJE | 22 | 660 | 056133 056134 056135 056136 056137 056140 056141 056142 056143 056144 056145 056146 ... |
| 056171-056206 | 14 | WOBJE | 0 | 0 |  |
| 056210-056250 | 33 | WOBJE | 1 | 30 | 056250 |
| 056262-056303 | 18 | WOBJE | 0 | 0 |  |
| 056511-056523 | 11 | GOBJI | 11 | 176 | 056511 056512 056513 056514 056515 056516 056517 056520 056521 056522 056523 |
| 061060-061070 | 9 | MDEAB | 0 | 0 |  |
| 061102-061107 | 6 | MDEAB | 0 | 0 |  |
| 064307-064325 | 15 | DLOBJ | 14 | 14 | 064307 064310 064311 064312 064313 064314 064315 064316 064317 064320 064321 064322 ... |
| 064601-064631 | 25 | CRNEW | 0 | 0 |  |
| 065105-065112 | 6 | GCFIL | 6 | 12 | 065105 065106 065107 065110 065111 065112 |
| 065137-065140 | 2 | GCFIL | 0 | 0 |  |
| 065266-065267 | 2 | FFILE | 0 | 0 |  |
| 066300-066300 | 1 | SOFT | 0 | 0 |  |
| 066455-066502 | 22 | SOFT | 0 | 0 |  |
| 066651-066663 | 11 | SOFT | 11 | 110 | 066651 066652 066653 066654 066655 066656 066657 066660 066661 066662 066663 |
| 066765-066767 | 3 | OFRND | 0 | 0 |  |
| 070762-070762 | 1 | FCL2 | 0 | 0 |  |
| 071345-071365 | 17 | FCL2 | 17 | 102 | 071345 071346 071347 071350 071351 071352 071353 071354 071355 071356 071357 071360 ... |
| 073341-073406 | 38 | CPFIL | 35 | 62 | 073341 073342 073343 073344 073345 073346 073350 073351 073352 073353 073354 073355 ... |
| 073430-073435 | 6 | CPFIL | 0 | 0 |  |
| 073437-073437 | 1 | CPFIL | 0 | 0 |  |
| 073644-073724 | 49 | CPFIL | 0 | 0 |  |
| 075317-075324 | 6 | RV6 | 6 | 18 | 075317 075320 075321 075322 075323 075324 |
| 075473-075474 | 2 | RV6 | 2 | 4 | 075473 075474 |
| 076441-076455 | 13 | GPAGE | 0 | 0 |  |
| 076545-076551 | 5 | GPAGE | 0 | 0 |  |
| 077156-077210 | 27 | REBUF | 0 | 0 |  |
| 100031-100102 | 42 | FREA | 0 | 0 |  |
| 101232-101250 | 15 | DEENT | 0 | 0 |  |
| 103745-103745 | 1 | SMAX | 0 | 0 |  |
| 103762-103762 | 1 | SMAX | 0 | 0 |  |
| 103777-104000 | 2 | SMAX | 0 | 0 |  |
| 104015-104016 | 2 | SMAX | 0 | 0 |  |
| 104170-104170 | 1 | MROBJ | 0 | 0 |  |
| 104335-104350 | 12 | MROBJ | 0 | 0 |  |
| 106253-106253 | 1 | RSPQE | 0 | 0 |  |
| 106350-106350 | 1 | APSPF | 0 | 0 |  |
| 106665-106667 | 3 | RUSCN | 0 | 0 |  |
| 107363-107363 | 1 | WDIEN | 0 | 0 |  |
| 107640-107677 | 32 | 500RD | 0 | 0 |  |
| 107753-107775 | 19 | 500RD | 0 | 0 |  |
| 110261-110300 | 16 | COPAG | 0 | 0 |  |
| 111610-111612 | 3 | MFFSC | 0 | 0 |  |
| 111724-111730 | 5 | MFFSC | 0 | 0 |  |
| 111742-111746 | 5 | MFFSC | 0 | 0 |  |
| 112221-112221 | 1 | RV14 | 0 | 0 |  |
| 123414-123414 | 1 | RMAGT | 0 | 0 |  |
| 126657-126701 | 19 | SAVDI | 0 | 0 |  |
| 126736-126757 | 18 | SAVDI | 0 | 0 |  |
| 127055-127066 | 10 | SAVDI | 0 | 0 |  |
| 127171-127173 | 3 | SAVDI | 0 | 0 |  |
| 131602-131614 | 11 | SRESD | 0 | 0 |  |
| 133726-133772 | 37 | RGPOO | 0 | 0 |  |
| 134420-134420 | 1 | DCPOO | 0 | 0 |  |
| 134553-134564 | 10 | RCPOO | 0 | 0 |  |
| 134727-134765 | 31 | WNKER | 0 | 0 |  |
| 135016-135052 | 29 | WBDIO | 0 | 0 |  |
| 137104-137105 | 2 | CRDIR | 0 | 0 |  |
| 137253-137253 | 1 | CRDIR | 0 | 0 |  |
| 137277-137277 | 1 | CRDIR | 0 | 0 |  |
| 137410-137411 | 2 | CRDIR | 0 | 0 |  |
| 137456-137456 | 1 | CRDIR | 0 | 0 |  |
| 140116-140117 | 2 | RNDIR | 0 | 0 |  |
| 141156-141156 | 1 | RLDIR | 0 | 0 |  |
| 142604-142611 | 6 | CLEAS | 0 | 0 |  |
| 142613-142613 | 1 | CLEAS | 0 | 0 |  |
| 143702-143702 | 1 | CRUSE | 0 | 0 |  |
| 144715-144727 | 11 | GIUSE | 0 | 0 |  |
| 145333-145333 | 1 | TAUSE | 0 | 0 |  |
| 146443-146443 | 1 | CHUSE | 0 | 0 |  |
| 146734-146734 | 1 | CLPAS | 0 | 0 |  |
| 147101-147101 | 1 | CRFRI | 0 | 0 |  |
| 147250-147250 | 1 | DLFRI | 0 | 0 |  |
| 147414-147414 | 1 | SFRIA | 0 | 0 |  |
| 154271-154271 | 1 | XRTRF | 0 | 0 |  |
| 154452-154472 | 17 | DUPAG | 0 | 0 |  |
| 154632-154632 | 1 | CHPAG | 0 | 0 |  |
| 155200-155203 | 4 | CHBIT | 0 | 0 |  |
| 155434-155434 | 1 | CHOBJ | 0 | 0 |  |
| 160412-160412 | 1 | LIALL | 0 | 0 |  |
| 161441-161442 | 2 | STARS | 0 | 0 |  |
| 162061-162061 | 1 | STPRI | 0 | 0 |  |
| 162416-162416 | 1 | LSPOQ | 0 | 0 |  |
| 165411-165536 | 86 | FFILI | 0 | 0 |  |
| 166410-166410 | 1 | SNSPC | 0 | 0 |  |
| 167232-167302 | 41 | SSFOR | 0 | 0 |  |
| 172770-173013 | 20 | TRAPR | 0 | 0 |  |

## Round 27: two more runs, programs doing their own file calls (2026-12-22)

- Disc: a fresh copy of the nd100x repository's `SMD0.IMG` for each run (checked equal to the original with cmp
  before use; the copies were deleted afterwards). One file put in with `ndtool --put`: `(SYSTEM)T1:SYMB`, the MAC text
  of probes-round25/MN02.mac between `)9BEG` and `)9END )9EOF`, CR LF, even parity (as npl-oracle.sh ORACLE_MAC=2).
- Emulator: nd100x 1.0.22 (git dfbd886-dirty, built 2026-12-19), `--pipe --boot=smd --trace`, driven by
  `tools/nd100x_expect.py`; each command waited on 4 s of silence; its stderr went straight into an awk counter of
  (P, fetched word, level) for P 026000-177777. Word check as above: a fetch counts only when the word equals
  006-S3FS.bin at that address.
- Run 1: MAC-1628C `)9ASSM T1:SYMB,"T1:LIST","T1:BRF"` (0 diagnostics), then file and user commands; several commands
  answered an earlier question (LIST-FILES asked OUTPUT FILE:), so BRF-LINKER did not run in this run.
- Run 2: the same with every command brought back to the @ prompt: MAC-1628C, BRF-LINKER-C01 (PROGRAM-FILE "T1P",
  LOAD T1, LIST-ENTRIES-UNDEFINED, EXIT: "No main entry", so no program to run), FIND-FILE, COPY-FILE,
  APPEND-SPOOLING-FILE, EXPAND-FILE, CREATE-FILE, SET-PERIPHERAL-FILE, OPEN-FILE / CLOSE-FILE, SET-TEMPORARY-FILE,
  SET-PERMANENT-OPENED, SET-FILE-ACCESS, RENAME-FILE, DELETE-FILE, CREATE-USER, GIVE-USER-SPACE, CREATE-FRIEND,
  SET-FRIEND-ACCESS, LIST-FRIENDS, DELETE-FRIEND, RENAME-USER, TAKE-USER-SPACE, SET-DEFAULT-FILE-ACCESS,
  SET-USER-PARAMETERS, LIST-USERS, DELETE-USER, LIST-DIRECTORIES-ENTERED, LIST-SPOOLING-QUEUE,
  DEFINE-SPOOLING-CONDITIONS, SAVE-DIRECTORY (each left at its first question), LIST-RT-OPENED-FILES.
- Result, both runs together: 10,264 matching addresses, 2,289 of them not in `trace-executed.txt`, every one of those
  on level 1 only. File: `trace-executed-r27.txt` (same format; counts summed over the two runs).
- Not-reached runs of round 26 (walk-not-reached.txt, 861 words in 78 runs): 82 words of 8 runs ran: FREA
  100031-100102 42 of 42, WOBJE 056046-056127 25 of 50, GIUSE 144715-144727 10 of 11, CRUSE 143702, RNUSE 144162,
  TAUSE 145333, CRFRI 147101, DLFRI 147250 (1 of 1 each). A word not executed here is still NOT proved to be data.
