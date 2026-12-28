# Every different word of ND's 45 NPL units, by cause, with a B50 column (2026-12-28, commit ef50d0797)

Follows `../nd-source-remaining3-2026-12-27/README.md`, the same two tables after `local_place` (the newest section of
`../nd-source-all-units-2026-12-26.md`).

**How it ran.** One Release build of the working tree at ef50d0797 in a new WSL `/tmp` folder (deleted after). Every
npl and mac call under `ulimit -v 2000000` and `timeout 60` (a wrapper script in that folder).
`../nd-source-all-units-2026-12-26/all_units.py` on all 45 units: J units in the corpus, `--build-macros`
`L07-BUILD-MACROS.MAC` and `IFILL-MACRO.MAC`, `--rounds 20`, `--build-listing s3vs-4.symb`. Result: **70,965 of
77,107 words equal, 6,142 different**, the same as `result-L07-local-place.json`. Then, unchanged and through the same
helpers as remaining3: classify.py, errs.py and account.py through `with_macros.py` + `fit_result.py` (account `--set
MACROS=LDXCM,ILDXC,ILDXS,STACM,STZCM --set CNV=`), groups.py, table.py, runs.py, b50.py, and drift.py through
`fit_result.py --drift-fit`. No older script needed a new adapter.

New here: `first_words.py` - prints the different words all_units.py itself compared in one group (the result's
`diffs`), from a given address, and the one before. Table 2's parting words come from it, not from drift.py's own
assembly.

## Table 1: every different word by class, with B50

326 `*"` blocks in the placed units: 23 B50 blocks (the same 23 as remaining3), 98 not read, 205 not B50.

| Class | Words | of them B50 | remaining3 (7b60b4194) |
|---|---|---|---|
| 1 after an npl error | 648 | 0 | 804 / 7 |
| 2 CAMAC block | 7 | 0 | 14 / 0 |
| 2 other library-mark block (position only) | 2,580 | 558 | 2,719 / 563 |
| 3 build-file macro (the 5 left out) | 68 | 0 | 344 / 0 |
| 4 name in no list | 677 | 281 | 676 / 282 |
| 5 unit not placed | 97 | 0 | 1,298 / 0 |
| unexplained | 2,065 | 244 | 2,320 / 374 |
| **All** | **6,142** | **1,083** | 8,175 / 1,226 |

Per unit: `table.txt`, `b50.txt`. Runs: `runs.txt` (60 largest), `b50.json` "runs".

## Table 2: the 10 largest runs not caused by B50

Run = runs.py (gaps of at most 8). "Parting word" = the first different word of the group in all_units' own `diffs`
read with `first_words.py`; drift.py's parting word is given where it disagrees.
drift.py's text is in `drift.txt` (also U35 g0 and U38 g22).

| # | Run (unit, group, first word, words) | First parting word in all_units' words | drift.py | Cause, in plain words |
|---|---|---|---|---|
| 1 | U06 g1, 044506, 424 | 044461 `AND (700`: ours 070043, L07 070045 (3 words before the run start, 10 words apart, so runs.py splits them) | 044506 (`JAZ`, *21 against *23) | Every pool use points 2 cells further in L07; at 044524 L07 has the line 324 `*)FILL` pool 2 cells longer. Same as remaining3 run 1. Why the pool is longer: not read |
| 2 | U36 g0, 123664, 341 | 123532 `BPIUS=*;0`: ours 000000, L07 005263 (the group's first word) | 123664 | From 123677 L07 has IOF, JPL I, ION (the `@LIB CXCPU` block) where ours has only the JMP. Same as remaining3 run 2 (`../npl-lib-blocks-2026-12-20.md` section 5). The data words at the group start: not read |
| 3 | U20 g28, 143563, 282 | 143467 `JMP ,0002`: ours 123551, L07 124024 | 143563 | The group starts at the B50 block of U20 line 1944 (`*"8N500 -8F5UD`, 1593 words in ND's listing, 0 in ours), placed at 143445; the first different word is 18 words after it, beyond b50.py's 8-word window. By position this is B50: GUESS, NOT VALIDATED. Counted here because the rule does not mark it |
| 4 | U15 g1, 072164, 168 | 072164 `JPL I (9ERR`: ours 135055, L07 135075 | same | Line 480: the pool cell is 16 words later in L07. From 072207 L07 has words ours does not (`RADD SA DD; TRA PVL; AND`) after line 495; shift +16 fits 9 of 32. Which statement that is: not read |
| 5 | U30 g12, 050745, 157 | 050664 `STA I (CSGNO`: ours 005101, L07 004404 | 050745 (`MIN I (CSGNO`) | L07 writes `STA 4,B` / `MIN 4,B`: CSGNO is a B-relative (DISP) name in ND's build; ours reaches it through a pool cell, so ours has extra pool cells and the pool uses after differ. The same kind as U24 in the newest all_units section. Why the image rules did not give CSGNO a DISP: not read |
| 6 | U20 g4, 136507, 156 | 135314 `LDA I (5HIST`: ours 045037, L07 025037 (another opcode) | 136507 | At 136507, inside the line 1544 `*)FILL` pool: shift +2 makes 29 of 32 equal, so L07 has 2 more pool cells. The 135314 word and which 2 cells: not read |
| 7 | U33 g0, 072476, 125 | 071771 `9CLO0=*;0`, then 071772-071775 `GCHEC`, `PROGR`, `USING`, `ND` =*;0: ours 000000, L07 other words | 072476 | Ours puts 5 stand-in cells at the group start for words of line 978's comment text (`GCHECK IF PROGRAM USING ND-500`, the npl error of run 10). At 072476 the pool cells are 7 words later in L07 (shift 0 fits 18 of 32 apart from the pool addresses). The link between the 5 cells and the 7: not read |
| 8 | U20 g7, 137726, 118 | 137726 `)FILL`: ours 137171, L07 137167 | same | From 137727 ours writes `STX *0`, `STA *0`, `JAF *0` for N5ME, LREG, N5SE, DBUA, UFU, UPIO, UNI, UERR: names our mac leaves undefined (class 4, 94 words). L07 has real addresses. Why these names are in no list: not read |
| 9 | U35 g0, 124776, 110 | 124776 `DATA(1FUGENER+...)` line 185: ours 050000, L07 000000 | same, "no 8 equal words within 600 back" | The image (044-S3IDPIT) holds only 000000 where ours has the DATA tables of lines 185-196. The group is compared where the image has no such table (placement, or filled at run time). Not read |
| 10 | U33 g7, 075102, 108 | 075055 `JPL I (CHDVB`: ours 135102, L07 135072 | 075102 | npl error at line 978 (`ZPREG-1=:ZPREG; GCHECK IF PROGRAM USING ND-500`, comment words with no `%`): the jump at 075104 is unresolved (`JAP *0`) and the pool 8 cells longer. Same as remaining3 run 10. Whether ND's line has a `%`: not read |

Next by size: U38 g22, 134514, 106 (class 4): the `*DHTAG` macro lines 844-856 write 000000 in ours; L07 has the
tag words, and shift +14 fits 27 of 32. Not read further.

## What changed against remaining3

- 2,033 fewer different words; B50 1,083 (was 1,226). Class 5 fell from 1,298 to 97 (U24 placed).
- Gone from the 10: U13 g7, U13 g16, U30 g14 (old run 5). New: U30 g12 (DISP name CSGNO), U35 g0, U33 g0 (5 stand-in
  cells of comment words).
- drift.py and all_units' words disagree on the parting word in 7 of 10 runs (1, 2, 3, 5, 6, 7, 10): drift.py walks
  back only over 8 equal words, so earlier different words more than 8 apart are not seen.

Not done (measure only): no fix; the "not read" points above.

## Files

`first_words.py` (new); `result-L07.json` (6.4 MB), `classify.txt`, `errs.json`, `groups.txt`, `account.json`,
`account.txt`, `table.txt`, `runs.txt`, `b50.json`, `b50.txt`, `drift.txt` (11 runs).
