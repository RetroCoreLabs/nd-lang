# 074-S3SXMK as one NPL text (L07), 2026-12-23

Goal: the L07 segment 074-S3SXMK ("Save of XMSG kernel") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `074-S3SXMK.npl` (the text), `074-S3SXMK.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 120000 | carve `segments/074-S3SXMK.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 074 `carved_load` 120000 and `disk_base` 120000 (`agree: true`) |
| length | 030 pages = 24 = 24,576 words, 120000-177777 | the same meta.json `size`; system json `disk_pages` 24; segment table record below |
| segment table record (027-S3ISGT, segment 074 at word 8 x 074) | `0 0 000150 000030 001037 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000150: page table 1, first page 50 (= 120000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 001037 (= 543, meta.json `madr_page` 543, system json `disk_madr` 543) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/074-S3SXMK/074-S3SXMK.symbols.txt` (567 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

md5 of every carved .bin: no other carved segment has the same bytes (md5 d3e1bc79...).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 074-S3SXMK` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 074-S3SXMK |
|---|---|
| words equal (our npl + our mac at 120000) | **24,576 of 24,576** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 2,699 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **30 / 30 / 0** / 10 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 561 / 531 (485) / 1 (9) |
| joins refused | 2 |
| words as declarations | 24,333 |
| `*` statements (json `star lines`) | 205 |
| text lines / lines with `=?` / @ICR blocks | 2,777 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 61 / 0 / 38 / 529 / 0 |
| full walk: code / data / not reached / code if calls return | 61 / 7 / 24,508 / 0 |
| number words not reached | 2 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (529): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

