# M06 020-S3SDT5 as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 020-S3SDT5 as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `020-S3SDT5.npl` (the text), `020-S3SDT5.json` (pieces, counts, proof, line check), `020-S3SDT5.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 000000 | carve `segments/020-S3SDT5.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 000000 (`agree: true`) |
| length | 64512 words, 000000-175777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 001400 000077 004217 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 2351 addresses, N500-SYMBOLS | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 021-S3NMS5 has the same bytes (md5) and the same base.

## The counts

| | 020-S3SDT5 |
|---|---|
| words equal | **64512 of 64512** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 7061 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **0 / 0 / 0** |
| pieces / data pieces | 2351 / 2351 |
| `*` statements | 0 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 0 / 2351 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
