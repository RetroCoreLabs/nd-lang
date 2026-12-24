# M06 126-S3SMTSE as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 126-S3SMTSE as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `126-S3SMTSE.npl` (the text), `126-S3SMTSE.json` (pieces, counts, proof, line check), `126-S3SMTSE.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 030000 | carve `segments/126-S3SMTSE.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 030000 (`agree: true`) |
| length | 4096 words, 030000-037777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 001114 000004 002033 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 449 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 127-S3IMTSE has the same bytes (md5) and the same base.

## The counts

| | 126-S3SMTSE |
|---|---|
| words equal | **4096 of 4096** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 589 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **0 / 0 / 0** |
| pieces / data pieces | 450 / 450 |
| `*` statements | 0 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 0 / 449 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
