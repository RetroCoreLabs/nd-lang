# 321B with T another terminal or device, and 347B against 230B (lane 2, 2026-12-13)

SINTRAN III VSX/500 L on nd100x (lane 2, pack ND5000.IMG copied for each run), ND-100 background
program of SYSTEM logged in on terminal 1, built with the real FMAC-1408D and BRF-LINKER-C01
(`tools/image/lane2-nd100.sh`). Nobody else was logged in during the runs: the script logs in only on
the console (terminal 1). Whether a telnet terminal was connected was not checked; the probes do
not read it. All numbers octal.

Printed per case: the case, S (skip) or N (P+1), A D T X at the return, then words 0 to 31B at X.
Areas start as 7777B words.

## 1. MOZY (`tools/image/nd100-probes/MOZY.MAC`), one boot

| Case | A T | Answer | Area |
|---|---|---|---|
| 1 | 7, 7 | S 7 27 7 343 | 0 3 0, the rest untouched |
| 2 | 1, 7 | S 1 27 7 403 | 30B words of 0, words 30B on untouched |
| 3 | 7, 2 | N 311 27 2 443 | untouched |
| 4 | 1, 177777B | N 174 27 177777 503 | untouched |

311B is THE SPECIFIED DEVICE IS NOT A TERMINAL, 174B ILLEGAL PARAMETER.

## 2. R21A (`tools/image/nd100-probes/R21A.MAC`), a new boot

| Case | A T | Answer | Area |
|---|---|---|---|
| 1 | 7, 44 | S 7 27 44 412 | 0 3 0, the rest untouched |
| 2 | 1, 44 | S 1 27 44 452 | 30B words of 0 |
| 3 | 6, 7 | S 6 27 7 512 | 023447 and 0s (the table, as for T 1) |
| 4 | 3, 7 | N 312 27 7 352 | X pointed into the program (the word there was 006006B, bit 1 set): 312B as for T 1 |
| 5 | 7, 3 | N 311 27 3 552 | untouched |
| 6 | 7, 400 | N 311 27 400 612 | untouched |
| 7 | 7, 7 | S 7 27 7 652 | 0 3 0 (the first function 7 on terminal 7 in this boot) |
| 10 | 2, 7 | S 2 27 7 712 | the area (7777B words) not written |
| 11 | 1, 7 | S 1 27 7 752 | 30B words of 7777B: what case 10 wrote |

The first R21A run hung with no output: the probe's own fault (`LDA CN` beyond the reach of a
relative address); the run above has `LDA I (CN`.

## 3. R21B (`tools/image/nd100-probes/R21B.MAC`), the same boot as the first R21A run

D 27B, X 33B in every case.

| Case | MON, A, T | Answer |
|---|---|---|
| 1 | 230B, 0, 1 | N 33 27 1 33 |
| 2 | 347B, 0, 1 | N 101025 27 1 33 |
| 3 | 230B, 0, 44 | N 33 27 44 33 |
| 4 | 227B, 12345, 44 | N 12345 27 44 33 |
| 5 | 230B, 0, 44 | N 12345 27 44 33 |
| 6 | 347B, 0, 44 | N 101025 27 44 33 |
| 7 | 347B, 0, 2 | N 101025 27 2 33 |
| 10 | 347B, 0, 100 | N 101025 27 100 33 |

347B does not give what 230B gives. 101025B is NNOTI, the word SERVE (047072B, the worker in
MCTAB[347B]) loads when word 1 of the NUCLEUS server datafield 125153B is 0 (NDInsight carve
`domino-nucleus-io/a-snucl-enkic.txt`, 047073B-047075B, 047116B-047123B). Whether case 4 set terminal
44B's characters or the caller's own was not separated by this probe.

## Built from this

ndmonlib 321B (T another terminal, T a device that is not a terminal) and 347B (ND-100 form);
ndmonlib `docs/BUGS.md` M42 and M104.
