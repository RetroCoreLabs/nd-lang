# 020-S3SDT5 as one NPL text (L07), 2026-12-23

Goal: the L07 segment 020-S3SDT5 ("ND-500 standard domains segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `020-S3SDT5.npl` (the text), `020-S3SDT5.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 000000 | carve `segments/020-S3SDT5.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 020 `carved_load` 000000 and `disk_base` 000000 (`agree: true`) |
| length | 077 pages = 63 = 64,512 words, 000000-175777 | the same meta.json `size`; system json `disk_pages` 63; segment table record below |
| segment table record (027-S3ISGT, segment 020 at word 8 x 020) | `0 0 001400 000077 004107 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 001400: page table 12, first page 00 (= 000000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 004107 (= 2119, meta.json `madr_page` 2119, system json `disk_madr` 2119) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/020-S3SDT5/020-S3SDT5.symbols.txt` (2,385 lines), N500-SYMBOLS | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

**020-S3SDT5 = 021-S3NMS5**: the carved .bin files compared word by word, 64,512 words, 0 differ (md5 672d0a83... both); base 0 / 0. Same bytes and same base, so 021-S3NMS5 is not made again (the pair rule). Its symbol list is N500-SYMBOLS (this one: N500-SYMBOLS).


## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 020-S3SDT5` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 020-S3SDT5 |
|---|---|
| words equal (our npl + our mac at 000000) | **64,512 of 64,512** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 7,060 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **0 / 0 / 0** / 0 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 2,385 / 2,385 (2,263) / 0 (0) |
| joins refused | 0 |
| words as declarations | 64,512 |
| `*` statements (json `star lines`) | 0 |
| text lines / lines with `=?` / @ICR blocks | 7,060 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 0 / 0 / 0 / 2,385 / 0 |
| full walk: code / data / not reached / code if calls return | 0 / 0 / 64,512 / 0 |
| number words not reached | 0 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (2,385): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 12 at a given time is not in the words.
3. Source links: not tried this round.


## Tool change (this round, general, each with a test seen failing first)

1. **A segment whose words are all 0** (disk-reverse.py `segment_content_end`). `whole_segment` took the last word
   that is not 0 with `max(...)` and stopped with "ValueError: max() arg is an empty sequence" on 020-S3SDT5. Measured
   on the carve: 011-S3ERRL, 020-S3SDT5, 021-S3NMS5, 040-S3FUDRT and 043-S3PATCH hold only zero words. Now such a
   segment is all zero tail (end = first address - 1) and the .json writes `content_end` null. For every other
   segment the value is the one `max` gave. Tests "content end: the last word not 0", "content end: a segment of zero
   words only ends before its first word" and "segment map: a segment of zero words only is one data piece" (failed
   first: AttributeError, no segment_content_end).
2. **An image that passes 177777 is refused by name** (disk-reverse.py `segment_does_not_fit`). 075-S3SXROU at its
   meta.json base 120000 holds 40,960 words: 16,384 of them past 177777. The first run gave 24,576 words equal and
   16,385 line mismatches with no stop. Now: "segment 075-S3SXROU: 40960 words from 120000 pass 177777: the base does
   not place the image". Tests "segment fits: ..." (failed first with the function taken out of a copy).
3. **The base comes from the segment table record when meta.json disagrees** (kernel-match.py `segment_table_base`,
   `place_by_segment_table`, called by `load_images`). The record in 027-S3ISGT (8 words at 8 x number, LOGADR word 2,
   first page bits 0-5, 1,024 words a page) is the pack's own table. Measured over every carved segment with a
   meta.json base: only 075-S3SXROU disagrees (meta 120000, record 000000). So every other image keeps its base. 075 at
   000000: 40,960 of 40,960 words equal, 0 npl errors; it is then the byte twin of 077-S3XROU with an equal base (077
   README). Tests "segment table base: ..." and "segment table base wins over meta.json, and the change is named"
   (failed first: AttributeError, no segment_table_base).

## Checks at the end (one run for every segment of this round)

| check | result |
|---|---|
| every new segment (folders npl-segment-NNN-*-2026-12-23 of this round) | all words equal, 0 npl errors, 0 mac diagnostics, every routine proved, line check 0 mismatches and 0 words in no line |
| 003, 006, 016, 017, 025, 026, 044, 050, 065, 066, resident (pass B with the committed walk-summary.json, kb-L07.json fresh) | every .npl and .json byte-equal to HEAD. Run after change 1; changes 2 and 3 move or refuse no committed image (measured: all fit, none has a base that disagrees with its record) |
| 066-S3IIPIT whole command again (pass A, walk, pass B, not-reached) | its folder byte-equal to HEAD (git diff empty) |
| test_disk_reverse.py / test_kernel_match.py / test_segment_walk.py | 0 failed / 0 failed / 0 failed |
| probe-set reverse (npl_rev_unit_tests) | 663 checks, 0 failed |
| corpus (fresh from npl_rev_units_tests, round-27 arguments) | U41-U45 744 of 3238, J 548 of 3231 (as round 2 of 065) |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | "100% tests passed, 0 tests failed out of 14"; the folder was deleted afterwards |

## Not made this round

| segments | why |
|---|---|
| 012, 021, 046, 054, 061, 062, 075, 101, 103, 105, 107, 111, 113, 115, 121, 123, 125, 127 | byte twin with an equal base of a made or committed segment; named in the twin's README |
| 130-CFT, 131-SEG131, 132-CCT, 133-SEG133, 134-SNA3270, 135-XFTRAD, 136-FSASG, 137-COSPOOL, 140-SEG140, 141-SEG141 | not placed: meta.json has no load address, and the carve has no symbol list folder for them. Their 027-S3ISGT records all read LOGADR 000100 (first page 0) with lengths equal to the carved sizes, but the system json marks each `agree: false` ("the carved file is from another state of the pack") with other bases (133, 134: 144000; 141: 014000), and 134 (0172 = 122 pages) and 140 (0161 = 113 pages) do not fit in 64 pages at any base. What would place them: a load address measured for the state of the pack the .bin files come from (the segment file and segment table of that state), or the program that maps them (its page table entries) |
