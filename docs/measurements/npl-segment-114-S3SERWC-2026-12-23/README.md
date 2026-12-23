# 114-S3SERWC as one NPL text (L07), 2026-12-23

Goal: the L07 segment 114-S3SERWC ("Save of ERS Watchdog program") as ONE NPL text in address order, made the way 066-S3IIPIT was made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the current rules. The browser files no routine
under this segment: every start comes from the symbol list and the proved walk.

Files: `114-S3SERWC.npl` (the text), `114-S3SERWC.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 000000 | carve `segments/114-S3SERWC.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 114 `carved_load` 000000 and `disk_base` 000000 (`agree: true`) |
| length | 020 pages = 16 = 16,384 words, 000000-037777 | the same meta.json `size`; system json `disk_pages` 16; segment table record below |
| segment table record (027-S3ISGT, segment 114 at word 8 x 114) | `0 0 000100 000020 001423 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000100: page table 1, first page 00 (= 000000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 001423 (= 787, meta.json `madr_page` 787, system json `disk_madr` 787) / 162000 | the record; system json `disk_sgsta` 162000, flags 5OK |
| symbol list | `re/segments-ref/114-S3SERWC/114-S3SERWC.symbols.txt` (1,510 lines), SYMBOL-1-LIST | meta.json `symbol_file` |
| browser routines of the segment | 0 | fresh kb-L07.json (1,017 routines) |

## Equal words (measured)

**114-S3SERWC = 115-S3IERWC**: the carved .bin files compared word by word, 16,384 words, 0 differ (md5 e1377706... both); base 0 / 0. Same bytes and same base, so 115-S3IERWC is not made again (the pair rule). Its symbol list is SYMBOL-1-LIST (this one: SYMBOL-1-LIST).


## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 066-S3IIPIT round 1, with
`--segment 114-S3SERWC` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Fresh Release build.

## The counts

| | 114-S3SERWC |
|---|---|
| words equal (our npl + our mac at 000000) | **16,384 of 16,384** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 2,455 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **6 / 6 / 0** / 2 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 1,511 / 1,505 (1,183) / 0 (0) |
| joins refused | 1 |
| words as declarations | 16,366 |
| `*` statements (json `star lines`) | 5 |
| text lines / lines with `=?` / @ICR blocks | 2,475 / 0 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 0 |
| probe_ops_measured | 50 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 82 / 0 / 15 / 1,495 / 0 |
| full walk: code / data / not reached / code if calls return | 82 / 0 / 16,302 / 0 |
| number words not reached | 0 runs (walk-not-reached.txt) |

## What is not proved

1. The symbol-list starts refused (1,495): each is a GUESS as an entry and is kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

