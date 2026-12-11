# 220B with X = 0, and 2B to every number 200B to 3777B, from an ND-100 program (2026-12-11)

Probes in `tools/image/nd100-probes/`, run with `tools/image/lane2-nd100.sh` (SINTRAN III VSX/500 L on
nd100x, the base pack ND5000.IMG, the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM), several boots
side by side. Raw console bytes read from each run's `session.log`. ndmonlib BUGS M95 and M10.

## 1. 220B DirectOpen with X = 0 (probe MONUC)

A the default type 'DATA', T the access code 0, X 0. Typed after the program started: `MONUC:MAC`
RETURN for case A, `NOSUCHFILEX` RETURN for case B (RUN_INPUT).

Raw bytes: `A` `MONUC:MAC` 015B ` S 000101`, then `B` `NOSUCHFILEX` 015B ` N 000056`.

- No prompt is printed; the name is echoed as typed and RETURN as a bare CR (no LF).
- An existing file opened: skip return, file number 101B in A.
- A name with no file: 056B NO SUCH FILE NAME at P+1.

This is what 50B does with X = 0 (probes MONQY, MONQZ). ndmonlib now passes the name read from the
terminal to the 50B path (it stopped by name before).

## 2. 2B 'B' to every number 200B to 3777B (probes MONUE to MONUL)

One 2B per number, in chunks: MONUE 200B-237B and MONUF 240B-277B print every number before the call;
MONUG 300B-777B, MONUH 1000B-1777B, MONUI 2000B-2777B, MONUJ 3000B-3777B print only answers other
than "N 123B", with a dot before every 100B numbers. MONUK (3400B-3477B, every number) and MONUL
(3500B-3777B) were run after MONUJ stopped.

Answer 5 DEVICE NOT RESERVED at P+1:

| Numbers |
|---|
| 200B-235B, 276B-277B |
| 500B, 540B-543B |
| 1000B-1005B, 1040B-1052B |
| 1236B-1247B, 1251B, 1253B, 1255B, 1257B, 1261B |
| 1400B-1411B, 1540B, 1560B |
| 3300B-3311B |

- Every other number from 200B to 3400B: 123B NOT OPEN FOR SEQUENTIAL WRITE at P+1.
- 1206B: skip return, A 102B; the byte B came out on the terminal that ran the program. Which
  device 1206B is was not found.
- 3401B: the program ended with `ERROR 14 AT 35363; OUTSIDE SEGMENT BOUNDS`, `PAGE NO.: 777`
  (error log: BAK01.35363B, SINTRAN III Runtime System). MONUJ ended the same way after 3311B.
- 3402B-3477B: not reached (the program had ended at 3401B).
- 3500B-3777B: MONUL printed the dot for 3500B and then nothing until it was stopped after 200 s; the
  number that never came back is not known.

ndmonlib now gives 5 for the listed numbers, 123B for the rest up to 3400B, and stops by name for
1206B, 3401B and everything from 3402B to 3777B. 22B was measured on 200B and 1000B only (5, probe
MONTF); for the rest of the list ndmonlib still gives 240B (open, M10).

## 3. 56B / 57B after ENABLE-TERMINATION-HANDLING (probe MONUD, not finished)

70B with `ENABLE-TERMINATION-HANDLING'` asked `RT OR BACKGROUND?` and, answered `BACKGROUND`, then
`TERMINAL NUMBER:`; the run had no answer for it and was stopped by ESCAPE. 57B before the command
came back at P+1 with A 0 and five words 0. The words after the command are still not
measured (M95).
