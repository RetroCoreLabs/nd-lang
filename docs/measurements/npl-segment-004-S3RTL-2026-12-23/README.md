# 004-S3RTL as one NPL text (L07), 2026-12-23

Goal: the L07 segment 004-S3RTL ("RT-Loader segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `004-S3RTL.npl` (the text), `004-S3RTL.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 030000 | carve `segments/004-S3RTL.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 004 `carved_load` 030000 and `disk_base` 030000 (`agree: true`) |
| length | 036 pages = 30 = 30,720 words, 030000-123777 | the same meta.json `size`; system json `disk_pages` 30; segment table record below |
| segment table record (027-S3ISGT, segment 004 at word 8 x 004) | `0 0 001114 000036 003664 000111 062000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 001114: page table 9, first page 14 (= 030000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 003664 (= 1972, meta.json `madr_page` 1972, system json `disk_madr` 1972) / 062000 | the record; system json `disk_sgsta` 062000, flags 5OK |
| symbol list | `re/segments-ref/004-S3RTL/004-S3RTL.symbols.txt` (353 lines), RTLO-SYMBOLS | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 a9c80e69...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 004-S3RTL` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 004-S3RTL |
|---|---|
| words equal (our npl + our mac at 030000) | **30,720 of 30,720** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 3,084 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **20 / 20 / 0** / 11 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 352 / 332 (318) / 1 (2) |
| joins refused | 1 |
| words as declarations | 30,243 |
| `*` statements (json `star lines`) | 249 |
| text lines / lines with `=?` / @ICR blocks | 3,205 / 5 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 233 / 0 / 21 / 332 / 0 |
| full walk: code / data / not reached / code if calls return | 327 / 18 / 30,375 / 0 |
| number words not reached | 2 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (332): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 9 at a given time is not in the words.
3. Source links: not tried this round.

