# The decompiler without rules A and B: what is lost, 2026-12-24

The owner asked for this on 2026-12-24 ("Measure the loss first"). It measures the two rules of the whole-segment
decompiler (tools/npl/disk-reverse.py, tools/npl/segment-walk.py) that are not proved. See
`npl-segment-006-S3FS-2026-12-21/README.md` rounds 35, 37 and 38.

- **A**: a JMP I / JPL I through a pointer cell goes to the cell's carved value. A load or store through a pointer cell
  names the word at the cell's carved value.
- **B**: routine starts that do not come from the segment's own symbol list, plus the code-or-data rules of
  disk-reverse.py.

Nothing in the repository was changed. The work used copies of tools/npl in a temporary folder, and they were
deleted afterwards.

## How each rule was turned off (the copies' diff against tools/npl, HEAD 2fd5af591)

| rule | change in the copy | cleanly off? |
|---|---|---|
| A, full walk | segment-walk.py `main`: both full walks (`run(...)` and `run(..., assume_return=True)`) get `cell_values=False`, as the proved walk already has | yes |
| A, loads and stores through a cell | segment-walk.py `step`: `if v:` became `if v and cell_values:`. The read or write at the cell's carved value is no longer recorded. **Found here:** the committed proved walk still recorded it (`cell_values=False` only stopped the jumps) | yes. It now applies to the proved walk too |
| A, `l_key` | no change. It already returns None for every I reference (since round 34) | already off |
| A, EXR values | no change. They are already used only when `cell_values` is true | already off |
| A, the browser's own walk (src/sintran-browser kb_flow.c 501-525) | **not turned off.** It is C code in the browser, and the browser file is an input. Since round 37 its code words count as code only where the proved walk reaches them (`keep_proved_code`). Its data kinds and routine line lists are still used | **no** |
| B, start rule (b) MCTAB and (c) proved walk | disk-reverse.py `start_proof`: only (a), the segment's own symbol list | yes |
| B, proved-walk entries | segment-walk.py `proved_entries`: only the segment's own list (no MCTAB) | yes |
| B, `code_candidate` | returns False | yes |
| B, `walk_entry_candidate` | returns False | yes |
| B, `dead_after_go`, `else_after_go`, flow after JPL | no change. Whole-segment mode already calls `words_to_mac` with `reach_only_code=True` (disk-reverse.py 567, and the calls at 1711, 3673, 3683, 3701), so these rules cannot make a word code there | already off |
| B, browser routine lines (`whole_segment`, `segment_map`) | **not turned off.** A taken routine's lines are the browser's lines. Without them a routine has no list of lines, so there is nothing to switch to. Browser code words that the proved walk does not reach are already data (`keep_proved_code`) | **no** |

## Commands

Fresh Release build (`cmake -DCMAKE_BUILD_TYPE=Release`; targets npl, npl-rev, mac, sintran-browser). Fresh browser
files: `sintran-browser --ndinsight <NDInsight> --version L07|K05|M06 -o kb-<V>.json`. Each segment's command is the
one in its committed README:

    # pass A (no --walk; rule A cannot change it, so A-off uses the committed tools' pass A and A+B-off uses B-off's)
    python3 -I <tools>/disk-reverse.py --npl <build>/npl --mac <build>/src/mac/mac --npl-rev <build>/npl-rev \
      --kb kb-<V>.json --carve <NDInsight>/tools/sintran-segment-carver/versions/<V>-VSX-500 --segment SEG \
      --symbols <symbols> --probes tests/npl/probes --join-forward [--sources <NDInsight>/SINTRAN  (L07 only)] \
      --work <work-a> --out-dir <a>
    # the walk
    python3 -I <tools>/segment-walk.py --mac <build>/src/mac/mac --kb kb-<V>.json --carve <carve> --segment SEG \
      --symbols <symbols> --entries <a>/SEG.json -o walk-summary.json
    # pass B: pass A's command plus --walk walk-summary.json --walk-code code, to its own folder
    # not reached: the walk's command plus --not-reached SEG.npl --npl <build>/npl --not-reached-out walk-not-reached.txt

`<symbols>`: for L07, `<carve>/re/segments-ref/SEG/SEG.symbols.txt`. For K05 and M06, the committed folder's
`SEG.symbols.txt`. For L07 006-S3FS there is no pass A: the walk's entries are the round-14 JSON
(`git show e113e5f63:docs/measurements/npl-segment-006-S3FS-2026-12-21/006-S3FS.json`), as in rounds 14-38.
`--probes` is given only because the copy lives in another folder. The value is the default of the repository's own
copy.

**Step 0 (the committed tools as a copy).** For L07 004-S3RTL, the copy made 004-S3RTL.npl, 004-S3RTL.json,
walk-summary.json and walk-not-reached.txt byte-equal to the committed files (cmp). The not-reached run's walk JSON
was byte-equal to walk-summary.json. For the other segments, the baseline columns below are the **committed files**.
The committed tools were not run again on them, for lack of time. So it is not shown that the copies' pass A equals
what made those folders (see the L07 resident under "Not explained").

## Coverage

The runs took 4.5-23 minutes per segment and variant. With at most 2 jobs at once, the 200-minute cap allowed 3
segments of the 135 committed ones, picked largest first by routine count. **Not run:** every other segment. That
includes all of K05 (its resident and its 006-S3FS were cut off unfinished when the cap was reached) and M06
006-S3FS, 017, 025 and 065.

Column meanings:

- **routines proved**: the JSON count.
- **code words**: words the proved walk reaches (`proved walk code words`).
- **browser code made data**: browser code words written as data (`browser code words written as data (not reached by the proved walk)`).
- **word-as-number `*` lines**: `star_lines_by_reason["word as number"]`, words written as plain numbers inside the code.
- **not-reached number words**: the sum of walk-not-reached.txt.

## L07

| | committed tools | A off | B off | A and B off |
|---|---|---|---|---|
| **006-S3FS**: routines proved (of routines) | 333 / 333 | 333 / 333 | 120 / 120 | 120 / 120 |
| code words / browser code made data | 2,371 / 4,175 | 2,371 / 4,175 | 2,366 / 3,919 | 2,366 / 3,919 |
| word-as-number `*` lines / not-reached number words | 1,193 / 420 | 1,199 / 562 | 642 / 59 | 642 / 160 |
| **resident common code**: routines proved | 358 / 358 | 415 / 415 | 125 / 125 | 125 / 125 |
| code words / browser code made data | 5,786 / 1,064 | 5,867 / 1,064 | 5,409 / 1,013 | 5,461 / 1,013 |
| word-as-number `*` lines / not-reached number words | 858 / 379 | 849 / 470 | 524 / 158 | 524 / 215 |
| **total, 2 segments**: routines proved | 691 | 748 | 245 | 245 |
| word-as-number `*` lines / not-reached number words | 2,051 / 799 | 2,048 / 1,032 | 1,166 / 217 | 1,166 / 375 |
| words equal / npl errors / mac diagnostics / line mismatches | 118,784 all / 0 / 0 / 0 | the same | the same | the same |

## M06

| | committed tools | A off | B off | A and B off |
|---|---|---|---|---|
| **resident common code**: routines proved | 356 / 356 | 356 / 356 | 130 / 130 | 130 / 130 |
| code words / browser code made data | 5,896 / 1,185 | 5,896 / 1,185 | 5,718 / 1,134 | 5,718 / 1,134 |
| word-as-number `*` lines / not-reached number words | 1,067 / 512 | 1,070 / 684 | 598 / 201 | 599 / 288 |
| words equal / npl errors / mac diagnostics / line mismatches | 64,512 all / 0 / 0 / 0 | the same | the same | the same |

## K05

Not measured: no segment finished inside the cap.

## What the numbers say

- **Every variant keeps every word equal**, with 0 npl errors, 0 mac diagnostics and 0 line mismatches.
- **A off loses no routine and almost no code** in these 3 segments: 006 and the M06 resident are equal in routines and
  code words. What changes is the full walk's reach. More number words are not reached (006: 420 to 562; M06
  resident: 512 to 684), and a few more words become word-as-number `*` lines (006: +6; M06: +3).
- **B off loses most routines**: 333 to 120 (006), 358 to 125 (L07 resident), 356 to 130 (M06 resident), about 64%.
  Their words become declarations, so word-as-number `*` lines and not-reached number words go down. That is not a
  gain: those words are no longer inside a routine at all. The proved walk keeps 92-99% of its code words (006: 2,366
  of 2,371).
- **A and B off** is B off, plus A's loss in walk reach (not-reached number words up again: 59 to 160 in 006).

## Not explained (GUESS, NOT VALIDATED)

- **L07 resident, A off has 57 more routines (415) than the committed text (358).** Pass A here was the copies' pass
  A, made fresh, while the committed folder was last made as "pass B with the committed walk-summary.json" (its round
  2026-12-23b). The committed tools were not run fresh on the resident. So the difference may come from the baseline
  and not from rule A. GUESS, NOT VALIDATED. The next step is to run the committed tools' full pipeline on the
  resident and compare it with the committed files.
- The same doubt holds for every segment except L07 004-S3RTL: the copies' committed-tools runs were not compared
  with the committed files byte for byte.
