# M06 016-S3SRPIT as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 016-S3SRPIT as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `016-S3SRPIT.npl` (the text), `016-S3SRPIT.json` (pieces, counts, proof, line check), `016-S3SRPIT.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 032000 | carve `segments/016-S3SRPIT.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 032000 (`agree: true`) |
| length | 52224 words, 032000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000115 000063 000163 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1787 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 016-S3SRPIT |
|---|---|
| words equal | **52224 of 52224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 7069 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **66 / 66 / 0** |
| pieces / data pieces | 1737 / 1671 |
| `*` statements | 1105 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 121 / 1666 |
| number word runs not reached | 23 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
