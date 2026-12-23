# 120-S3SPRMA as one NPL text (L07), 2026-12-23

Goal: the L07 segment 120-S3SPRMA ("Save of Processor Manager server") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `120-S3SPRMA.npl` (the text), `120-S3SPRMA.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 030000 | carve `segments/120-S3SPRMA.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 120 `carved_load` 030000 and `disk_base` 030000 (`agree: true`) |
| length | 064 pages = 52 = 53,248 words, 030000-177777 | the same meta.json `size`; system json `disk_pages` 52; segment table record below |
| segment table record (027-S3ISGT, segment 120 at word 8 x 120) | `0 0 001114 000064 001533 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 001114: page table 9, first page 14 (= 030000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 001533 (= 859, meta.json `madr_page` 859, system json `disk_madr` 859) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/120-S3SPRMA/120-S3SPRMA.symbols.txt` (1,871 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

**120-S3SPRMA = 121-S3IPRMA**: the carved .bin files compared word by word, 53,248 words, 0 differ (md5 235c79e2... both); base 30000 / 30000. Same bytes and same base, so 121-S3IPRMA is not made again (the pair rule). Its symbol list is SYMBOL-1-LIST (this one: SYMBOL-1-LIST).


## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 120-S3SPRMA` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 120-S3SPRMA |
|---|---|
| words equal (our npl + our mac at 030000) | **53,248 of 53,248** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 5,651 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **1 / 1 / 0** / 0 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 1,872 / 1,871 (1,522) / 0 (0) |
| joins refused | 1 |
| words as declarations | 53,235 |
| `*` statements (json `star lines`) | 6 |
| text lines / lines with `=?` / @ICR blocks | 5,657 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 13 / 0 / 1 / 1,870 / 0 |
| full walk: code / data / not reached / code if calls return | 13 / 6 / 53,229 / 0 |
| number words not reached | 0 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (1,870): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 9 at a given time is not in the words.
3. Source links: not tried this round.

