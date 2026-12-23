# 007-S3DMAC as one NPL text (L07), 2026-12-23

Goal: the L07 segment 007-S3DMAC ("DMAC segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `007-S3DMAC.npl` (the text), `007-S3DMAC.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 064000 | carve `segments/007-S3DMAC.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 007 `carved_load` 064000 and `disk_base` 064000 (`agree: true`) |
| length | 034 pages = 28 = 28,672 words, 064000-153777 | the same meta.json `size`; system json `disk_pages` 28; segment table record below |
| segment table record (027-S3ISGT, segment 007 at word 8 x 007) | `0 0 001132 000034 003723 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 001132: page table 9, first page 32 (= 064000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 003723 (= 2003, meta.json `madr_page` 2003, system json `disk_madr` 2003) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/007-S3DMAC/007-S3DMAC.symbols.txt` (765 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 a1129d16...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 007-S3DMAC` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 007-S3DMAC |
|---|---|
| words equal (our npl + our mac at 064000) | **28,672 of 28,672** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 4,320 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **24 / 24 / 0** / 8 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 761 / 737 (699) / 3 (7) |
| joins refused | 3 |
| words as declarations | 27,139 |
| `*` statements (json `star lines`) | 1,504 |
| text lines / lines with `=?` / @ICR blocks | 4,374 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 1 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 54 / 0 / 29 / 736 / 0 |
| full walk: code / data / not reached / code if calls return | 213 / 22 / 28,437 / 0 |
| number words not reached | 6 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (736): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 9 at a given time is not in the words.
3. Source links: not tried this round.

