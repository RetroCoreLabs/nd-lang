# 050-S3I5PIT as one NPL text (L07), 2026-12-23

Goal: the L07 segment 050-S3I5PIT ("Image of 5PIT segment") as ONE NPL text in address order, made the way
044-S3IDPIT was made (`docs/measurements/npl-segment-044-S3IDPIT-2026-12-22/README.md`, round 1). No rule was added for
this segment; the general tool changes of this round are in the 066-S3IIPIT README, section "Tool change".

Files: `050-S3I5PIT.npl` (the text), `050-S3I5PIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach: none, the file is one empty line).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 026000 | carve `segments/050-S3I5PIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 050 `carved_load` and `disk_base` 026000 (`agree: true`) |
| length | 5 pages = 5,120 words, 026000-037777 (content ends 037474) | meta.json `size`; system json `disk_pages` 5; the record below |
| segment table record (027-S3ISGT, segment 050 at word 8 x 050) | `0 0 000113 000005 002306 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000113: page table 1, first page 013 (= 026000) | the split of 006-S3FS round 38 |
| MADR / SGSTA | 002306 (= 1222, meta.json `madr_page`, system json `disk_madr` 1222) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/050-S3I5PIT/050-S3I5PIT.symbols.txt` (6 lines) | meta.json `symbol_file` N500-SYMBOLS |

## Equal words (measured)

`equal_word_segments` found one pair: **050-S3I5PIT = 046-S3S5PIT** (the carved .bin files byte for byte equal, both
base 026000; 046 has the same LOGADR 000113 and length 5, MADR 000414 = 268). Not seen in the committed segments before.
The browser files 17 routines under 050 and none under 046.

## The browser's 17 routines of 050

None is taken. The json: 17 "not taken (no list name, not reached by the proved walk)"; of them 1 rests on a
SYMBOL-1-LIST name only and 1 is an MCTAB entry whose page table is not proved. The symbol list has 6 lines; the walk
refuses all 6 starts, so the proved walk has no code.

## Command

Fresh kb-L07.json; pass A, the walk, pass B (`--walk walk-summary.json --walk-code code`), the not-reached run, as
044-S3IDPIT round 1 with `--segment 050-S3I5PIT` and its own symbol list. The not-reached run's walk JSON is
byte-equal to walk-summary.json.

## The counts

| | 050-S3I5PIT |
|---|---|
| words equal (our npl + our mac at 026000) | **5,120 of 5,120** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 431 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **0 / 0 / 0** (no routine: nothing to prove) |
| pieces / data pieces (named from the symbol list) / joins | 7 / 7 (5) / 0 |
| words as declarations / `*` lines | 5,120 (all) / 0 |
| text lines | 448 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| proved walk: code words / entries / symbol-list starts accepted / refused | 0 / 0 / 0 / 6 |
| full walk: not reached | 5,120 |
| number words not reached | 0 |

## What is not proved

1. That the segment holds no code is a GUESS, NOT VALIDATED: the walk shows only that no start is proved. The browser
   decodes 17 routines here; none has a proof this tool accepts.
2. Page table 1 at 026000-037777 at run time is not in the words.

## Checks at the end

See the 065-S3SIPIT README, section "Checks at the end".

## Round 2026-12-23b: SUBR names that label no line; the .json made again

Tool change (disk-reverse.py, `unlabelled_entries`): a symbol-list name inside a routine piece is a SUBR name only when it labels a line of the routine's own text. When the word it names became a word our npl writes itself (a pool word after EXIT, a word of an INTEGER ARRAY), the routine is proved again without that name, and the other routines write the address as any address with no label. Found on the resident common code: RTREF 004007, LAMIH 004376 and SYLDT 004377 were SUBR names with no label, and 7 literals naming them assembled to 0 with no npl error. Also `file_stem`: the .npl and .json file names take the segment key with a blank as '-'. Tests: three new cases in test_disk_reverse.py, seen failing (3 failed) with the two functions taken out, passing with them.

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. No entry of this text was such a name: the .npl is byte-equal to the one before. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |
