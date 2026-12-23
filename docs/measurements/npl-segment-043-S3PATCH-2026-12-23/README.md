# 043-S3PATCH as one NPL text (L07), 2026-12-23

Goal: the L07 segment 043-S3PATCH ("Used for patching purposes") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `043-S3PATCH.npl` (the text), `043-S3PATCH.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 174000 | carve `segments/043-S3PATCH.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 043 `carved_load` 174000 and `disk_base` 174000 (`agree: true`) |
| length | 002 pages = 2 = 2,048 words, 174000-177777 | the same meta.json `size`; system json `disk_pages` 2; segment table record below |
| segment table record (027-S3ISGT, segment 043 at word 8 x 043) | `0 0 000276 000002 004506 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000276: page table 2, first page 76 (= 174000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 004506 (= 2374, meta.json `madr_page` 2374, system json `disk_madr` 2374) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/043-S3PATCH/043-S3PATCH.symbols.txt` (112 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 620f0b67...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 043-S3PATCH` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 043-S3PATCH |
|---|---|
| words equal (our npl + our mac at 174000) | **2,048 of 2,048** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 271 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **0 / 0 / 0** / 0 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 112 / 112 (103) / 0 (0) |
| joins refused | 0 |
| words as declarations | 2,048 |
| `*` statements (json `star lines`) | 0 |
| text lines / lines with `=?` / @ICR blocks | 271 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 0 / 0 / 0 / 112 / 0 |
| full walk: code / data / not reached / code if calls return | 0 / 0 / 2,048 / 0 |
| number words not reached | 0 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (112): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 2 at a given time is not in the words.
3. Source links: not tried this round.

