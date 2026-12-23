# K05 030-S3SM5 as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 030-S3SM5 ("ND-500 System Monitor segment") as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the same tools and rules. Overview of all K05 images, the
symbol-list tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`.

Files: `030-S3SM5.npl` (the text), `030-S3SM5.json` (pieces, counts, proof, line check), `030-S3SM5.symbols.txt` (the segment's own symbol list,
tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 040000 | carve `segments/030-S3SM5.meta.json` load_address 40000; the 027-S3ISGT record (below); system json `disk_base` 040000 (`agree: true`) |
| length | 49,152 words, 040000-177777 | meta.json size; system json `disk_pages` 48 |
| segment table record (027-S3ISGT, word 8 x 030) | `000000 000000 000520 000060 001576 000111 062001 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1,237 addresses, N500-SYMBOLS | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |
| browser routines of the segment | 0 | fresh kb-K05.json |

## Equal words (measured)

**030-S3SM5 = 062-S3SSM5**: the carved .bin files byte for byte equal (md5), base 040000 / 040000. 062-S3SSM5 is not made again (the pair rule).

## The counts

| | 030-S3SM5 |
|---|---|
| words equal | **49,152 of 49,152** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 5,336 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **16 / 16 / 0** |
| pieces / data pieces | 1,232 / 1,216 |
| `*` statements | 453 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 21 / 1216 |
| number word runs not reached | 4 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
