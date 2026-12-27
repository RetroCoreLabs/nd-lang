# Every different word of ND's 45 NPL units, by cause, with a B50 column (2026-12-27, commit 7b60b4194)

Follows `../nd-source-remaining2-2026-12-27/README.md`. Question: sort the different words of the newest all-units run
into classes again, and mark which of them sit in or after a `*"NAME` / `*"-NAME` block that ND's build assembled and
ours did not (B50, `../nd-l07-marks-2026-12-27/README.md`). Then the 10 largest runs not caused by B50.

**How it ran.** One Release build of the working tree at 7b60b4194 in a new WSL `/tmp` folder (deleted after). Every
npl and mac call ran under `ulimit -v 2000000` and `timeout 60` (the timeout through a small wrapper script in that
folder). `../nd-source-all-units-2026-12-26/all_units.py` on all 45 units: J units in the corpus, `--build-macros`
`L07-BUILD-MACROS.MAC` and `IFILL-MACRO.MAC`, `--rounds 20`, `--build-listing s3vs-4.symb`. Result: **68,525 of
76,700 words equal, 8,175 different**, the same totals as the newest section of `../nd-source-all-units-2026-12-26.md`.
Then classify.py, errs.py, groups.py, account.py (`--set` as in remaining2), table.py, runs.py, b50.py, drift.py.

New helpers in this folder (nothing copied from other folders):
- `fit_result.py`: account.py stopped on U04 (`assert len(groups) == len(last)`: 4 groups where 2 were compared).
  all_units.py now does two things the older scripts do not do when they build the text again. It places some labels
  by another address (`label_fit`, 19 units), and it defines some names after the unit (`defined_after`: U27, U30,
  U37). The helper reads both from the result file and adds them to those scripts' `label_groups` and
  `compile_unit` calls. One part repeats all_units' own code: when the end of the text is not assembled, the names are
  defined after the last line that wrote a word. That check sits inside `run_unit` and cannot be called on its own,
  so it is written again there (8 lines). errs.py, account.py and drift.py ran through it.
- `b50.py`: the B50 column. A **B50 block** is a `*"` line of the unit whose block has more than 0 words in ND's
  listing (`blocks.l07_block`) and 0 words in ours (`blocks.our_block`). A **B50 word** is a different word in a run
  (runs.py: gaps of at most 8 words) in the same label group that starts within 8 words of a B50 block's placed start,
  at or after that start. It reuses blocks.py, runs.py, drift_fit.fit and fit_result.install.
  The listing is ND's s3vs-4 build, not an L07 listing. The marks README, section 3, found that every block with a
  size in that listing is assembled.

Large files: `result-L07.json` (8.0 MB, all_units.py), `account.json` (1.3 MB). Smaller: `b50.json`, `errs.json`.

## Table 1: every different word by class, with B50

326 `*"` blocks in the placed units: 23 are B50 blocks, 98 could not be read (one of the two lengths was not found),
205 are not B50.

| Class | Words | of them B50 | How sure |
|---|---|---|---|
| 1 after an npl error | 804 | 7 | measured (records); groups in `groups.txt` |
| 2 CAMAC block (U43, U37) | 14 | 0 | measured |
| 2 other library-mark block | 2,719 | 563 | account.py's class is position only |
| 3 build-file macro, the 5 left out of L07-BUILD-MACROS.MAC | 344 | 0 | measured |
| 4 name in no list | 676 | 282 | measured (undefined names) |
| 5 unit not placed (U01, U03, U24) | 1,298 | 0 | by name in account.py; no runs |
| unexplained | 2,320 | 374 | no cause event |
| **All** | **8,175** | **1,226** | |

The B50 blocks (unit, unit.npl line, EXPR, words in ND's listing; `b50.json` "blocks"):
U14 326/364/425 `-8BACS`, `-8BACS BADAD` (118, 24, 65); U15 229 `8REA1+8REA2` (40); U20 1944 `8N500 -8F5UD` (1593),
3171 `8N500 -8MTRA` (8); U26 11 blocks `-8N500` (lines 387-2096); U30 2084/2141/2634/3840 `-8BACS` (136, 26, 52, 1746);
U33 1047 `8FDI1+8FDI2` (189); U38 147 `-8DIMI` (2). A listing length runs to the next `*"` line, so a large number
such as 1593 includes everything up to that line.

**A gap in the rule:** U20's `8N500 -8F5UD` block is placed at 143445. drift.py parts U20 group 28 exactly there, but
runs.py starts that run 78 words later, at 143563, so b50.py does not count it. By its parting word that run is B50.
It is left out of table 2 for that reason. Its 282 words are not in the B50 column above. So the B50 column is a
lower count.

Per unit: `table.txt`. Runs: `runs.txt` (60 largest), `b50.json` "runs" (`b50_from` set = B50).

## Table 2: the 10 largest runs not caused by B50

`drift.txt` and `drift11.txt` (drift.py through fit_result.py), with `groups.txt` for the npl errors.

| # | Run (unit, group, first word, words) | Parting word | Cause, in plain words |
|---|---|---|---|
| 1 | U06 g1, 044506, 424 | 044506 `JAZ`: ours `*21`, L07 `*23` | The same as remaining2 run 1: the pool of line 324 (`*)FILL`) has 2 more cells in L07. Why: not read |
| 2 | U36 g0, 123664, 341 | 123664 `LDA (ALFUN`: ours `*43`, L07 `*47` | The same as remaining2 run 2: L07 has the 3 words of the `@LIB CXCPU` block (123677 IOF, JPL I, ION) and the JMP of `@LIB CXCPU-,`; ours has only the JMP. These are NPL `@LIB` blocks, not MAC `"` blocks, so they are not B50. Known open point (`../npl-lib-blocks-2026-12-20.md` section 5) |
| 3 | U13 g7, 037471, 169 | 036651, the group's first word; no equal word at any shift up to 16 | ND's listing has `SEGIN: A:=L=:LSTCALLER` at that L07 address; ours has line 837 (`IF A=0 GO OUT`). The group is compared against other code (placement). Why: not read |
| 4 | U15 g1, 072164, 168 | 072164 `JPL I (9ERR`: ours `*-109`, L07 `*61` | Line 480. Ours takes a cell 109 words back (an earlier pool); L07 has a cell 61 words ahead (the next pool). Every later pool word differs the same way. What cell 072007 holds in ours, and why our mac takes it: not read |
| 5 | U30 g14, 050745, 160 | 050625, the group's first word; no shift fits | L07 there: `SAX 1; SAA 64; LDT; JPL; JPL`. ND's listing at that address: `*PL024=*` / `OVFIB: X:=1; A:=100; T:=LPHYSPAGE; CALL GET...`. Ours there: line 1930 `IF "MCLGPAGE"><0`. So L07 holds OVFIB's code where ours holds the code after it. Why ours lacks it here: not read |
| 6 | U20 g4, 136507, 156 | 135357 (drift walked back the full 600 words) | At 135360 a shift of +7 makes 32 of 32 words equal: L07 has 7 more words before line 1232, after the `RBUS` and `)FILL` of line 1214. Which 7 words: not read |
| 7 | U13 g16, 060724, 130 | 060724, the group's first word | The image (010-S3RTFIL) holds only 000000 there. The group is compared in an image that does not hold this code (placement). Why that image was chosen: not read |
| 8 | U33 g0, 072476, 125 | 072476 `LDX I (CCBPT`: ours `*53`, L07 `*60` | The code is the same and the pool cells are 7 words later in L07, so the pool holds 7 more cells before CCBPTERM's in L07. Which cells: not read |
| 9 | U20 g7, 137726, 118 | 137651, the group's first word; no shift fits | L07 there: `JMP I *45; RAND` pairs. ND's listing: `% ENTRIES FOR PATCHING IN ADDRS TO NEW "DRIVER-LEVEL" MON...` with `M517: GO NORMMC; 0/\0`, `M520:` ... So L07 has a table of `GO NORMMC; 0/\0` entries here; ours has line 883 (`CALL XTER500`). Whether that table sits in a `*"` block that ours skips: not read |
| 10 | U33 g7, 075102, 108 | 075102 `LDX I (RTREF`: ours `*47`, L07 `*39`; 075104 ours `JAP *0`, L07 `JAP *9` | An npl error at line 978 (`ERROR IN EXPR. -USING-`, 61 words after it): the line is `ZPREG-1=:ZPREG; GCHECK IF PROGRAM USING ND-500`, comment words with no `%` in the text we compile. The refused statement leaves the jump at 075104 unresolved (`*0`) and the pool 8 cells longer. Whether ND's original line has a `%` there: not read |

## What this says

- B50 accounts for at least 1,226 of the 8,175 different words, plus U20 g28's 282 by its parting word (the rule
  above misses it). 98 blocks could not be read, so the true share is not known.
- None of the 10 runs is B50. Four have the cause read: an `@LIB` block (2), and an npl error on what looks like
  comment text without `%` (10). Two look like placement (3, 7). Two have more literal-pool cells in L07 (1, 8). In
  three, L07 has code ours does not have at that place (5, 6, 9). The cell placement of run 4 is not read.

Not done (measure only): no fix; the "not read" points above.

## Files

- `fit_result.py`, `b50.py` (new helpers, above).
- `result-L07.json`, `classify.txt`, `errs.json`, `groups.txt`, `account.json`, `account.txt`, `table.txt`,
  `runs.txt`, `b50.json`, `b50.txt` (per-unit block counts and table 1), `drift.txt` (runs 1-9 and U20 g28),
  `drift11.txt` (run 10).
