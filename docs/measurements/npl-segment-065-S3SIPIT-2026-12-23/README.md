# 065-S3SIPIT as one NPL text (L07), 2026-12-23

Goal: the L07 segment 065-S3SIPIT ("Save of IPIT") as ONE NPL text, made as 044-S3IDPIT round 1. No rule was added for
this segment; the general tool changes of this round are in the 066-S3IIPIT README, section "Tool change".

Files: `065-S3SIPIT.npl`, `065-S3SIPIT.json`, `walk-summary.json`, `walk-not-reached.txt`.

## What the tools take from the L07 data

| fact | value | source |
|---|---|---|
| base | 032000 | carve `segments/065-S3SIPIT.meta.json`; system json segment 065 `carved_load` and `disk_base` 032000 (`agree: true`) |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | meta.json; system json `disk_pages` 51 |
| segment table record (027-S3ISGT, word 8 x 065) | `0 0 000115 000063 000331 000111 162000 0` | carved `segments/027-S3ISGT.bin` |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000) | the split of 006-S3FS round 38 |
| MADR / SGSTA | 000331 (= 217, system json `disk_madr` 217) / 162000 (write permit set) | the record; system json |
| symbol list | `re/segments-ref/065-S3SIPIT/065-S3SIPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json |

## Equal words

065-S3SIPIT.bin equals 066-S3IIPIT.bin byte for byte (same base 032000), so `equal_word_segments` gives 065 the 24
browser routines filed under 066; the browser files none under 065. **065-S3SIPIT.npl equals 066-S3IIPIT.npl apart from
the segment name** (`diff` with the name made the same: 0 lines). All counts equal 066's (066 README): 52,224 of
52,224 words equal, 0 npl errors, 0 mac diagnostics, line check 7,675 lines and 0 mismatches, 59 routines and 59
proved, 0 failing, 4 browser starts taken (segment symbol list), 1,858 `*` lines, 1,618 number words not reached in
44 runs. The not-reached run's walk JSON is byte-equal to walk-summary.json.

## Checks at the end (one run for 050, 065, 066 and the resident image)

| check | result |
|---|---|
| 050-S3I5PIT | 5,120 of 5,120 words, 0 errors, no routine, line check 0 |
| 066-S3IIPIT, 065-S3SIPIT | 52,224 of 52,224 words, 0 errors, 59 of 59 routines proved, line check 0 |
| resident SINTRAN-DATA_commoncode | **NOT EQUAL: 7 words differ** (its README); open |
| 003, 006, 016, 017, 025, 026, 044 (pass B with the committed walk-summary.json) | every .npl byte-equal to HEAD; every .json differs from HEAD in ONE line only, `"probe_ops_measured": 58` now 50 (tool change 1 in the 066 README). The committed json files were not rewritten |
| test_disk_reverse.py | 0 failed (4 new checks, 3 of them seen failing first) |
| probe-set reverse (npl_rev_unit_tests) | 663 checks, 0 failed (as round 2) |
| corpus (fresh from npl_rev_units_tests, round-27 arguments) | U41-U45 **744 of 3238**, J **548 of 3231**. Not comparable with round 2 (737 of 3196, 530 of 3179): the totals differ, so the corpus input changed. decompile-corpus.py uses none of the changed functions (it calls words_to_mac, assemble, compare_words, decode, listing_rows, flow, load_perm). That the change comes from the npl commit e7638520c is a GUESS, NOT VALIDATED |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards |

## Round 2026-12-23b: SUBR names that label no line; the .json made again

Tool change (disk-reverse.py, `unlabelled_entries`): a symbol-list name inside a routine piece is a SUBR name only when it labels a line of the routine's own text. When the word it names became a word our npl writes itself (a pool word after EXIT, a word of an INTEGER ARRAY), the routine is proved again without that name, and the other routines write the address as any address with no label. Found on the resident common code: RTREF 004007, LAMIH 004376 and SYLDT 004377 were SUBR names with no label, and 7 literals naming them assembled to 0 with no npl error. Also `file_stem`: the .npl and .json file names take the segment key with a blank as '-'. Tests: three new cases in test_disk_reverse.py, seen failing (3 failed) with the two functions taken out, passing with them.

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. 3 entries of this text were such names (`entries_without_label` in the .json). The text changes only where they stood: the SUBR lists are shorter (a list that no longer needs two lines loses its @ICR/@CR pair). All words still equal. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |

Corpus totals (the GUESS of round 2, now validated): the corpus was made fresh (npl_rev_units_tests, round-27
arguments): U41-U45 744 of 3238, J 548 of 3231, as round 2. The only compiler commit after the 3196 measurement
(28f5e2cfd) is e7638520c; the prelude folder and the units are unchanged. Taking out of corpus.jsonl the routines whose
source heads a period chain with an INTEGER POINTER declared in the SUBR (the case e7638520c lets compile; before it our
npl gave ILL. OPERATION for every pointer there, read in its diff of parse_operand) leaves, in the held-out and J sets,
only BSCPC of U42 and BSCPC of J06 (TTIF."LRSA"). Without those two routines decompile-corpus.py gives 737 of 3196 and
531 of 3179: the totals are exactly round 1's. So the totals moved because e7638520c compiles BSCPC. J's equal count is
531, not 530: one more J statement equal from the tool changes since, not looked into.
