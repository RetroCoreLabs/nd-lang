# 022-S3RFAC as one NPL text (L07), 2026-12-23

Goal: the L07 segment 022-S3RFAC ("Remote file access segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `022-S3RFAC.npl` (the text), `022-S3RFAC.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 026000 | carve `segments/022-S3RFAC.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 022 `carved_load` 026000 and `disk_base` 026000 (`agree: true`) |
| length | 062 pages = 50 = 51,200 words, 026000-171777 | the same meta.json `size`; system json `disk_pages` 50; segment table record below |
| segment table record (027-S3ISGT, segment 022 at word 8 x 022) | `0 0 000313 000062 004305 000111 062001 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000313: page table 3, first page 13 (= 026000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 004305 (= 2245, meta.json `madr_page` 2245, system json `disk_madr` 2245) / 062001 | the record; system json `disk_sgsta` 062001, flags 5OK |
| symbol list | `re/segments-ref/022-S3RFAC/022-S3RFAC.symbols.txt` (1,785 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 55d697c8...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 022-S3RFAC` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 022-S3RFAC |
|---|---|
| words equal (our npl + our mac at 026000) | **51,200 of 51,200** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 5,414 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **3 / 3 / 0** / 0 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 1,786 / 1,783 (1,444) / 0 (0) |
| joins refused | 0 |
| words as declarations | 51,156 |
| `*` statements (json `star lines`) | 27 |
| text lines / lines with `=?` / @ICR blocks | 5,425 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 18 / 0 / 3 / 1,782 / 0 |
| full walk: code / data / not reached / code if calls return | 18 / 1 / 51,181 / 0 |
| number words not reached | 2 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (1,782): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 3 at a given time is not in the words.
3. Source links: not tried this round.

