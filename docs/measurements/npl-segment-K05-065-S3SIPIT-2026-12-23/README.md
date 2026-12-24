# K05 065-S3SIPIT as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 065-S3SIPIT ("Save of IPIT") as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the same tools and rules. Overview of all K05 images, the
symbol-list tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`.

Files: `065-S3SIPIT.npl` (the text), `065-S3SIPIT.json` (pieces, counts, proof, line check), `065-S3SIPIT.symbols.txt` (the segment's own symbol list,
tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 000000 | carve `segments/065-S3SIPIT.meta.json` load_address 0; the 027-S3ISGT record (below); system json `disk_base` 000000 (`agree: true`) |
| length | 65,536 words, 000000-177777 | meta.json size; system json `disk_pages` 64 |
| segment table record (027-S3ISGT, word 8 x 065) | `000000 000000 000100 000100 015070 000121 160000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 2,588 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |
| browser routines of the segment | 0 | fresh kb-K05.json |

## Equal words (measured)

None: no other K05 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 065-S3SIPIT |
|---|---|
| words equal | **65,536 of 65,536** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 8,857 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **84 / 84 / 0** |
| pieces / data pieces | 2,587 / 2,503 |
| `*` statements | 1,737 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 91 / 2497 |
| number word runs not reached | 26 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).

## The source column "L?"

The carve catalogue gives this segment's source column as "L?", and the system json says "the pack has no name for this
segment". Measured: these 65,536 words are NOT the L07 065-S3SIPIT words (L07's .bin is 52,224 words, md5 61be6de0...;
cmp differs from the first byte), and not M06's 065 (md5 5ee8f892...). They are K05's own words: the carver's
`K-VSX-500/segment-facts.json` record 0065 S3SIPIT gives madr 6712, segle 64, load address 0, flag 000121, confidence
"K (correct disk SINTRAN-K05-XMSG-2026)", name_source "L-derived" (only the NAME was taken from L07 by number; that is
the "L?"). The disk's own segment-table record (carved 027-S3ISGT.bin, record 065, read word for word) agrees:
`000000 000000 000100 000100 015070 000121 160000 000000` (base 0, 64 pages, page 015070 = 6712, flag 000121). So these
are 64 pages from page 6712 of K05's SEGFIL0. Why they differ from L07's and M06's 065 is not known.
