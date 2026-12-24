# M06 017-S3SMPIT as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 017-S3SMPIT as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `017-S3SMPIT.npl` (the text), `017-S3SMPIT.json` (pieces, counts, proof, line check), `017-S3SMPIT.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 032000 | carve `segments/017-S3SMPIT.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 032000 (`agree: true`) |
| length | 52224 words, 032000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000115 000063 000246 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1787 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 026-S3IMPIT has the same bytes (md5) and the same base.

## The counts

| | 017-S3SMPIT |
|---|---|
| words equal | **52224 of 52224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 9160 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **125 / 125 / 0** |
| pieces / data pieces | 1554 / 1429 |
| `*` statements | 2560 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 77 / 273 / 1514 |
| number word runs not reached | 96 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
