# 016-S3SRPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 016-S3SRPIT ("Save of RPIT", GUESS from the carver's name only) as ONE NPL text in address
order, made the way 017-S3SMPIT was made (`docs/measurements/npl-segment-017-S3SMPIT-2026-12-22/README.md`, round 1)
with the rules of 006-S3FS rounds 37-40. No rule was added for this segment and no tool was changed: every tool ran on
016-S3SRPIT without a failure.

Files: `016-S3SRPIT.npl` (the text), `016-S3SRPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/016-S3SRPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 016 `carved_load` and `disk_base` 032000 |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; system json `disk_pages` 51; segment table record below |
| segment table record (027-S3ISGT, segment 016 at word 8 x 016) | `0 0 000115 000063 000163 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000) | the split of 006-S3FS round 38 |
| MADR / SGSTA | 000163 (= 115, system json `disk_madr` 115) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/016-S3SRPIT/016-S3SRPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json `symbol_file` |

Page table 1 is shared by 016, 017, 025, 026, 065 and 066 over 032000-177777 (017 README). 016 differs from
025-S3IRPIT in 178 words (listed in the 025 README).

**Browser.** The fresh L07 browser file files no routine under 016-S3SRPIT, so every routine of this text comes from
`walk_entry_candidate` (a word of the proved walk), as in 017.

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). Exactly as 017-S3SMPIT round 1, with
`--segment 016-S3SRPIT` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json.

## The counts

| | 016-S3SRPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 6,869 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **71 / 71 / 0** / 10 |
| pieces / data pieces (named from the symbol list) / joins | 1,741 / 1,670 (1,404) / 21 (63 pieces joined) |
| words as declarations | 49,157 |
| `*` statements (json `star lines`) | 890 (581 of them a word written as a number) |
| text lines / lines with `=?` | 7,239 / 29 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| browser routines of the segment / taken / not taken | 0 / 0 / 0 |
| proved walk: code words / entries / symbol-list starts accepted / refused | 1,178 / 0 / 128 / 1,654 |
| full walk: code / data / not reached | 1,499 / 204 / 50,521 |
| number words not reached | 573 in 21 runs (walk-not-reached.txt) |

Full walk, the 1,623 refused symbol-list starts by reason: meets a word 804; the called code's returns are not known
572; JPL target computed at run time 120; far jump through a cell whose value is not known 63; JMP target computed 23;
EXR 19; P set from a register 10; reaches a word its own code reads or writes 5; reaches a word the proved code reads
or writes 3; pointer cell of a reached JPL I / JMP I 2; call through a cell whose value is not known 2.

## What is not proved

1. The symbol-list starts: SYMBOL-1-LIST holds names of every segment on page table 1, so an address in it is a GUESS
   as an entry, kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. What "RPIT" holds: not looked at. Source links: not tried this round.

## Tool change

None. No tool failed on this segment.

## Checks at the end

| check | result |
|---|---|
| 016-S3SRPIT: words equal / errors / proved / line check | 52,224 of 52,224 / 0 / 71 of 71 routines / 0 mismatches |
| 006-S3FS, 003-S3CP, 017-S3SMPIT, 044-S3IDPIT (their commands, committed walk JSON) | .npl and .json byte-equal to HEAD, all four |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 659 checks, 0 failed |
| corpus U41-U45 / J, statements equal (fresh corpus, round-27 arguments) | 737 of 3196 / 530 of 3179 |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | see 025-S3IRPIT README (same run) |

## Next (in order)

1. The 178 words where 016 and 025 differ (025 README): what writes them.
2. The 573 number words not reached (21 runs).
