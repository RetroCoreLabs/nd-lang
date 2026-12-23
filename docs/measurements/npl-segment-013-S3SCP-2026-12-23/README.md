# 013-S3SCP as one NPL text (L07), 2026-12-23

Goal: the L07 segment 013-S3SCP ("Save of command segment") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `013-S3SCP.npl` (the text), `013-S3SCP.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 026000 | carve `segments/013-S3SCP.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 013 `carved_load` 026000 and `disk_base` 026000 (`agree: true`) |
| length | 065 pages = 53 = 54,272 words, 026000-177777 | the same meta.json `size`; system json `disk_pages` 53; segment table record below |
| segment table record (027-S3ISGT, segment 013 at word 8 x 013) | `0 0 000113 000065 000706 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000113: page table 1, first page 13 (= 026000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 000706 (= 454, meta.json `madr_page` 454, system json `disk_madr` 454) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/013-S3SCP/013-S3SCP.symbols.txt` (1,900 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 d608a40a...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 013-S3SCP` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 013-S3SCP |
|---|---|
| words equal (our npl + our mac at 026000) | **54,272 of 54,272** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 5,975 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **21 / 21 / 0** / 9 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 1,885 / 1,864 (1,517) / 4 (19) |
| joins refused | 3 |
| words as declarations | 53,849 |
| `*` statements (json `star lines`) | 85 |
| text lines / lines with `=?` / @ICR blocks | 6,083 / 8 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 4 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 336 / 0 / 38 / 1,862 / 0 |
| full walk: code / data / not reached / code if calls return | 381 / 59 / 53,814 / 18 |
| number words not reached | 5 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (1,862): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

