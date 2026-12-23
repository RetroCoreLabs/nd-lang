# K05 segments as NPL texts (overview, and 003-S3COM), 2026-12-23

Goal: the SINTRAN K05 segments, each as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`, `npl-segment-020-S3SDT5-2026-12-23/README.md`): same
tools, same rules. One folder for each K05 image, `npl-segment-K05-<NNN-NAME>-2026-12-23`.

## What the tools take from the K05 data, and where it comes from

| fact | source |
|---|---|
| carved words, base, length | `<NDInsight>/tools/sintran-segment-carver/versions/K-VSX-500/segments` (read only), kernel-match.py `load_images` |
| segment table record | carved `segments/027-S3ISGT.bin`, read word for word for all 35 segments |
| names | `<NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/K05` only (taken from the same disk as the carve, that folder's README). Never K03, never L07 |
| browser file | made fresh: `sintran-browser --ndinsight <NDInsight> --version K05 -o kb-K05.json` (1,077 routines, 8,311 symbols) |

**Placement**: for each of the 35 segments the 027-S3ISGT record base equals the meta.json base, and the system json
(`SINTRAN/kernel-browser/sintran-K05-system.json`) marks each one `agree: true`. No disagreement, so no image is moved.
Every segment has a base, so none is unplaced for lack of a base.

**Symbol lists**: the K05 carve has no `re/segments-ref` folder, and NDInsight's make-segment-ref.py maps K-VSX-500 to
K03. New tool `tools/npl/segment-symbols.py` makes the per-segment list in the same form, from the version's SYMBOLS
folder (a parameter) and the tables named in meta.json `symbol_file`, over the placed range. Each list is kept in its
folder as `<SEG>.symbols.txt`. Proof of the form: the tool's L07 output for 066-S3IIPIT, 006-S3FS and 020-S3SDT5 is
byte-equal to the carver's lists. Test `tools/npl/test_segment_symbols.py` (5 cases), seen failing first (the tool was not there yet).
033-S3XMSGP and 034-S3XMSGD name `XMSG-SYMBOL-LIST`. K05's folder does not have that file, so those segments get no
names. The list's first line says so.

**`--sources` was not given** (L07 used `<NDInsight>/SINTRAN`). That folder holds the sources and symbols of other
versions, and the option is used only to choose between names. So K05 texts take no input from another version.

## Command (each image)

segment-symbols.py, then as 044-S3IDPIT round 1: pass A (`--join-forward`), the walk with pass A's JSON, pass B
(`--walk walk-summary.json --walk-code code`), the not-reached run (with pass A's JSON). For every done image below,
the not-reached run's walk JSON is byte-equal to walk-summary.json. Fresh Release build.

## Done (every one: all words equal, 0 npl errors, 0 mac diagnostics, every routine proved, line check 0 mismatches and 0 words in no line)

| segment | base | words | routines (all proved) | text lines |
|---|---|---|---|---|
| 010-S3RTFIL | 000000 | 65,536 | 0 | 6,235 |
| 037-S3RTD | 000000 | 65,536 | 0 | 6,235 |
| 065-S3SIPIT | 000000 | 65,536 | 84 | 8,857 |
| 020-S3SDT5 | 000000 | 64,512 (all zero) | 0 | 6,305 |
| 013-S3OPCSV | 026000 | 54,272 | 35 | 5,896 |
| 016-S3SRPIT | 026000 | 54,272 | 60 | 7,567 |
| 017-S3SMPIT | 026000 | 54,272 | 123 | 10,161 |
| 025-S3IRPIT | 026000 | 54,272 | 134 | 11,208 |
| 003-S3COM | 030000 | 53,248 | 30 | 5,708 |
| 022-S3RFAC | 026000 | 45,056 | 0 | 4,692 |
| 030-S3SM5 | 040000 | 49,152 | 16 | 5,336 |
| 034-S3XMSGD | 000000 | 40,960 | 0 (no symbol list) | 3,414 |
| 044-S3IDPIT | 004000 | 35,840 | 0 | 3,877 |
| 004-S3RTL | 030000 | 30,720 | 19 | 3,049 |
| 007-S3DMAC | 064000 | 28,672 | 9 | 2,973 |
| 033-S3XMSGP | 120000 | 24,576 | 0 (no symbol list) | 2,049 |
| 024-S3SSGT | 000000 | 16,384 | 0 | 2,357 |
| 027-S3ISGT | 000000 | 16,384 | 0 | 2,357 |
| 014-S3ERRP | 030000 | 10,240 | 0 | 1,126 |
| 036-S3TAD | 110000 | 10,240 | 0 | 1,247 |
| 011-S3ERRL | 000000 | 8,192 (all zero) | 0 | 1,409 |
| 046-S3S5PIT | 026000 | 5,120 | 0 | 430 |
| 040-S3FUDRT | 150000 | 4,096 (all zero) | 0 | 362 |
| 045-S3ISYS | 130000 | 3,072 | 2 | 573 |
| 061-S3IERD | 112000 | 2,048 | 0 | 178 |
| 043-S3PATCH | 174000 | 2,048 | 0 | 256 |
| 031-S3SSPD | 150000 | 1,024 | 0 | 100 |
| 041-S3IMED | 026000 | 1,024 | 6 | 189 |
| 005-S3ERRS | 130000 | 1,024 | 1 | 323 |

Counts in each folder's `<SEG>.json`; each folder has its own round-1 README. 065-S3SIPIT: the carve's catalogue gives its source column as "L?",
and the system json says the pack has no name for it, but its record and base agree. Measured: its 65,536 words are not
L07's 065-S3SIPIT (52,224 words, md5 61be6de0...) nor M06's (md5 5ee8f892...): cmp differs from the first byte.
GUESS, NOT VALIDATED: the words may be from another state of the pack. The text is equal to the carved words either way.

## Twins (same bytes and same base, within K05: md5 of every .bin, bases from load_images): not made again

| made | twin not made |
|---|---|
| 006-S3FS (open, below) | 012-S3FSSV |
| 017-S3SMPIT | 026-S3IMPIT |
| 020-S3SDT5 | 021-S3NMS5 |
| 030-S3SM5 | 062-S3SSM5 |
| 046-S3S5PIT | 050-S3I5PIT |

## Open (not made)

| image | why |
|---|---|
| 006-S3FS (and its twin 012) | segment-walk.py stops in the proved walk (run(), `cell_values=False`): `the pointer cells do not settle (3 sets)`. Measured with the cell sets of each pass: pass 1 0 cells, pass 2 281, pass 3 278 (154755, 155042, 155044 dropped). With those three as cells, the words that read them are not reached, so they are no cells. Without them, those words are reached again and they are cells again: a two-set swing, and the tool stops loudly by design. Not fixed: which set is right needs a rule for a cell whose own reader is reached only when it is not a cell, with a test and the L07 check. That did not fit this round |
| resident SINTRAN-DATA_commoncode | run again after the WSL restart: it finishes, but the text is NOT equal: 4 npl errors (DOUBLE DEF of 9ERR, 9FLEA, FYLLI; ILL. ELEM 9FLER) and 34,817 of 64,512 words differ. Folder `npl-segment-K05-resident-SINTRAN-DATA_commoncode-2026-12-23` holds the failing result and its README. Tool defect, not fixed this round |

## Checks

| check | result |
|---|---|
| each done image | as in the table heading |
| L07 regeneration (pass B with the committed walk-summary.json, fresh kb-L07.json, compared with `git --no-optional-locks show HEAD:` and cmp) | 003, 006, 066, resident: .npl and .json byte-equal to HEAD. 077: .npl byte-equal; .json differs in one count only, `browser routines also of the segments with equal words and base`: HEAD [] , now ["075-S3SXROU"]. 075 moved to base 0 by the record rule in the same commit d504cfe62, so the committed 077 .json predates that rule taking effect for it. No tool of this round touches it |
| probe set (npl_rev_unit_tests) | 663 checks, 0 failed |
| corpus | NOT RUN: decompile-corpus.py needs --units-mac, --symbols, --work, --npl, --npl-rev, and the round-27 values are not written down where this round found them |
| test_segment_symbols.py | 0 failed |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | "100% tests passed, 0 tests failed out of 14"; the folder was deleted afterwards |
