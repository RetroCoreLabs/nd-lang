# 077-S3XROU as one NPL text (L07), 2026-12-23

Goal: the L07 segment 077-S3XROU ("XMSG xrouter segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `077-S3XROU.npl` (the text), `077-S3XROU.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 000000 | carve `segments/077-S3XROU.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 077 `carved_load` 000000 and `disk_base` 000000 (`agree: true`) |
| length | 050 pages = 40 = 40,960 words, 000000-117777 | the same meta.json `size`; system json `disk_pages` 40; segment table record below |
| segment table record (027-S3ISGT, segment 077 at word 8 x 077) | `0 0 000200 000050 002760 000010 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000200: page table 2, first page 00 (= 000000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 002760 (= 1520, meta.json `madr_page` 1520, system json `disk_madr` 1520) / 162000 | the record; system json `disk_sgsta` 162000, flags (none) |
| symbol list | `re/segments-ref/077-S3XROU/077-S3XROU.symbols.txt` (2,360 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |
| system json note | the carved file name differs from the pack's name | the system json |

## Equal words (measured)

075-S3SXROU: meta.json base 120000, its 027-S3ISGT record `0 0 000100 000050 001067 000111 162000 0` gives 000000 (first page 00); the tools take the record (kernel-match.py `place_by_segment_table`). The 120000 is in the segment-facts.json of the carve for segment 0075: `load_address_oct` 120000, `address_range` 120000:177777 (24 pages, the record says 050 = 40), `confidence` medium, note "manual#75 name=S3SXMK (used live name)". At 120000 the 40,960 words pass 177777 (16,384 words outside; disk-reverse now refuses that, `segment_does_not_fit`); at the record base 000000 our text gives 40,960 of 40,960 words equal, 0 npl errors (measured, the run kept in no folder).

**077-S3XROU = 075-S3SXROU**: the carved .bin files compared word by word, 40,960 words, 0 differ (md5 8c8b9ac4... both); base 0 / 0. Same bytes and same base, so 075-S3SXROU is not made again (the pair rule). Its symbol list is SYMBOL-1-LIST (this one: SYMBOL-1-LIST).


## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 077-S3XROU` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 077-S3XROU |
|---|---|
| words equal (our npl + our mac at 000000) | **40,960 of 40,960** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 5,038 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **37 / 37 / 0** / 20 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 2,357 / 2,320 (1,950) / 2 (5) |
| joins refused | 3 |
| words as declarations | 40,753 |
| `*` statements (json `star lines`) | 31 |
| text lines / lines with `=?` / @ICR blocks | 5,150 / 4 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 1 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 126 / 0 / 45 / 2,315 / 0 |
| full walk: code / data / not reached / code if calls return | 126 / 25 / 40,809 / 0 |
| number words not reached | 4 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (2,315): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 2 at a given time is not in the words.
3. Source links: not tried this round.


## 2026-12-23: .json regenerated

Only one line changed: "browser routines also of the segments with equal words and base" was `[]` and is now
`["075-S3SXROU"]`. The .npl is byte-equal.
