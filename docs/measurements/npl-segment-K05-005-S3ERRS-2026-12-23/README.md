# K05 005-S3ERRS as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 005-S3ERRS ("System segment for error program") as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the same tools and rules. Overview of all K05 images, the
symbol-list tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`.

Files: `005-S3ERRS.npl` (the text), `005-S3ERRS.json` (pieces, counts, proof, line check), `005-S3ERRS.symbols.txt` (the segment's own symbol list,
tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 130000 | carve `segments/005-S3ERRS.meta.json` load_address 130000; the 027-S3ISGT record (below); system json `disk_base` 130000 (`agree: true`) |
| length | 1,024 words, 130000-131777 | meta.json size; system json `disk_pages` 1 |
| segment table record (027-S3ISGT, word 8 x 005) | `000000 000000 000754 000001 001057 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 278 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |
| browser routines of the segment | 0 | fresh kb-K05.json |

## Equal words (measured)

None: no other K05 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 005-S3ERRS |
|---|---|
| words equal | **1,024 of 1,024** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 323 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **1 / 1 / 0** |
| pieces / data pieces | 278 / 277 |
| `*` statements | 1 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 1 / 277 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
