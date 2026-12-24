# M06 030-S3SM5 as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 030-S3SM5 as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `030-S3SM5.npl` (the text), `030-S3SM5.json` (pieces, counts, proof, line check), `030-S3SM5.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 040000 | carve `segments/030-S3SM5.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 040000 (`agree: true`) |
| length | 49152 words, 040000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000520 000060 002357 000111 062001 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1531 addresses, N500-SYMBOLS | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 062-S3SSM5 has the same bytes (md5) and the same base.

## The counts

| | 030-S3SM5 |
|---|---|
| words equal | **49152 of 49152** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 5219 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **15 / 15 / 0** |
| pieces / data pieces | 1527 / 1512 |
| `*` statements | 31 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 20 / 1511 |
| number word runs not reached | 2 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
