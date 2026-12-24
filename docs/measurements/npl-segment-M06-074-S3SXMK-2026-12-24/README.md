# M06 074-S3SXMK as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 074-S3SXMK as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `074-S3SXMK.npl` (the text), `074-S3SXMK.json` (pieces, counts, proof, line check), `074-S3SXMK.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 102000 | carve `segments/074-S3SXMK.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 102000 (`agree: true`) |
| length | 31744 words, 102000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000141 000037 001037 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 705 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 076-S3XMK (pack name S3XMSGP) has the same bytes (md5) and the same base.

## The counts

| | 074-S3SXMK |
|---|---|
| words equal | **31744 of 31744** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 3663 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **12 / 12 / 0** |
| pieces / data pieces | 703 / 691 |
| `*` statements | 410 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 16 / 689 |
| number word runs not reached | 9 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
