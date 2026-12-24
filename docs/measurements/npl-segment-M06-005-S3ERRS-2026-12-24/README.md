# M06 005-S3ERRS as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 005-S3ERRS as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `005-S3ERRS.npl` (the text), `005-S3ERRS.json` (pieces, counts, proof, line check), `005-S3ERRS.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 144000 | carve `segments/005-S3ERRS.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 144000 (`agree: true`) |
| length | 1024 words, 144000-145777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000762 000001 004032 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 267 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 005-S3ERRS |
|---|---|
| words equal | **1024 of 1024** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 314 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **2 / 2 / 0** |
| pieces / data pieces | 267 / 265 |
| `*` statements | 2 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 2 / 265 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
