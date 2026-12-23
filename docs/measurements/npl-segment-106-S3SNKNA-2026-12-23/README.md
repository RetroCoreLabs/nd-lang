# 106-S3SNKNA as one NPL text (L07), 2026-12-23

Goal: the L07 segment 106-S3SNKNA ("Save of NUCLEUS name server") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `106-S3SNKNA.npl` (the text), `106-S3SNKNA.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 000000 | carve `segments/106-S3SNKNA.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 106 `carved_load` 000000 and `disk_base` 000000 (`agree: true`) |
| length | 100 pages = 64 = 65,536 words, 000000-177777 | the same meta.json `size`; system json `disk_pages` 64; segment table record below |
| segment table record (027-S3ISGT, segment 106 at word 8 x 106) | `0 0 000100 000100 001323 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000100: page table 1, first page 00 (= 000000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 001323 (= 723, meta.json `madr_page` 723, system json `disk_madr` 723) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/106-S3SNKNA/106-S3SNKNA.symbols.txt` (2,927 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

**106-S3SNKNA = 107-S3INKNA**: the carved .bin files compared word by word, 65,536 words, 0 differ (md5 ba0b4ae6... both); base 0 / 0. Same bytes and same base, so 107-S3INKNA is not made again (the pair rule). Its symbol list is SYMBOL-1-LIST (this one: SYMBOL-1-LIST).


## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 106-S3SNKNA` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 106-S3SNKNA |
|---|---|
| words equal (our npl + our mac at 000000) | **65,536 of 65,536** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 7,595 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **3 / 3 / 0** / 0 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 2,921 / 2,918 (2,502) / 2 (9) |
| joins refused | 0 |
| words as declarations | 65,385 |
| `*` statements (json `star lines`) | 65 |
| text lines / lines with `=?` / @ICR blocks | 7,619 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 98 / 0 / 10 / 2,917 / 0 |
| full walk: code / data / not reached / code if calls return | 98 / 0 / 65,438 / 0 |
| number words not reached | 2 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (2,917): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

