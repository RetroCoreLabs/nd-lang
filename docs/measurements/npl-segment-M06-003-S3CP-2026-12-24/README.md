# M06 segments as NPL texts (overview, and 003-S3CP), 2026-12-24

Goal: the SINTRAN M06 segments and the resident common code, each as ONE NPL text in address order, made as the K05
segments were made (`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`): same tools, same rules. One
folder for each M06 image, `npl-segment-M06-<NNN-NAME>-2026-12-24`. No tool was changed this round.

## What the tools take from the M06 data, and where it comes from

| fact | source |
|---|---|
| carved words, base, length | `<NDInsight>/tools/sintran-segment-carver/versions/M-VSX-500` (read only), kernel-match.py `load_images` |
| segment table record | carved `segments/027-S3ISGT.bin`, read word for word for every carved segment |
| names | `<NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/M06` only, tables as named in each meta.json `symbol_file` (the resident: SYMBOL-1-LIST, SYMBOL-2-LIST). Never K05, never L07 |
| browser file | made fresh: `sintran-browser --ndinsight <NDInsight> --version M06 -o kb-M06.json` (1,039 routines, 10,485 symbols) |

**`--sources` was not given**, as for K05: M06 texts take no input from another version.

## Placement check

The carve's segment names were copied from L07 by number (carve README). So for each of the 76 carved segments the
meta.json base, page count and MADR were compared with the record of the same number in M06's own 027-S3ISGT
(base = LOGADR bits 0-5 x 1024, word 3 = pages, word 4 = MADR), and with the pack's table as the system json
(`SINTRAN/kernel-browser/sintran-M06-system.json`, from `ndtool -v --segments`) gives it:

| segments | result |
|---|---|
| 003-127 (69 segments) | base, pages, MADR and flag equal to the 027-S3ISGT record; the system json marks each `agree: true`; the live copy `inputs/segment-table-bank2.bin` has the same records |
| 130-CFT, 131-SEG131, 132-CCT, 133-SEG133, 134-SNA3270, 135-XFTRAD, 136-FSASG | the pack's table disagrees with the carve (system json `agree: false`, "start address or length differ"): 130 is 64 pages there, 48 carved; 132 has base 144000 and 14 pages there, base 0 and 32 pages carved; 134 is 43 pages and printed XMSGCMD there, 113 pages carved. 134 and 135 are also 115,712 words, more than one 64K address space. **Reported, not made** |

**Pack names that differ from the carve's borrowed names** (system json `disk_name`): 076-S3XMK is S3XMSGP, 077-S3XROU
is S3XMSGD, 122-S3SEVMS is S3SPWRS, 123-S3IEVMS is S3IPWRS. The folder takes the pack's name (122-S3SPWRS); the
tools take the carve file name as the segment key. The others have the pack's name.

## Command (each image)

As K05: segment-symbols.py (`--carve <carve> --symbols-dir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/M06 --segment SEG`,
the resident with `--tables SYMBOL-1-LIST,SYMBOL-2-LIST`), then pass A (`--join-forward`), the walk with pass A's JSON,
pass B (`--walk walk-summary.json --walk-code code`), the not-reached run (with pass A's JSON; its walk JSON written to
its own name and compared). For every image below the not-reached run's walk JSON is byte-equal to walk-summary.json.
Fresh Release build.

## Done (every one: all words equal, 0 npl errors, 0 mac diagnostics, every routine proved, line check 0 mismatches and 0 words in no line)

| segment | base | words | routines (all proved) | text lines |
|---|---|---|---|---|
| 010-S3RTFIL | 000000 | 65,536 | 0 | 6,255 |
| 037-S3RTD | 000000 | 65,536 | 1 | 6,262 |
| 106-S3SNKNA | 000000 | 65,536 | 7 | 7,606 |
| 020-S3SDT5 | 000000 | 64,512 | 0 | 7,061 |
| resident SINTRAN-M-DATA_commoncode | 000000 | 64,512 | 356 | 14,787 |
| 116-S3SERWD | 000000 | 57,344 | 0 | 6,742 |
| 102-S3SXMFI | 000000 | 55,296 | 1 | 7,005 |
| 006-S3FS | 026000 | 54,272 | 317 | 8,352 |
| 013-S3SCP | 026000 | 54,272 | 20 | 5,977 |
| 003-S3CP | 030000 | 53,248 | 17 | 5,867 |
| 104-S3SNKSE | 030000 | 53,248 | 1 | 5,642 |
| 114-S3SERWC | 000000 | 53,248 | 1 | 6,422 |
| 120-S3SPRMA | 030000 | 53,248 | 1 | 5,642 |
| 122-S3SPWRS | 030000 | 53,248 | 34 | 7,158 |
| 124-S3SBOPC | 030000 | 53,248 | 2 | 5,668 |
| 016-S3SRPIT | 032000 | 52,224 | 66 | 7,069 |
| 017-S3SMPIT | 032000 | 52,224 | 125 | 9,160 |
| 025-S3IRPIT | 032000 | 52,224 | 143 | 11,485 |
| 065-S3SIPIT | 032000 | 52,224 | 44 | 6,961 |
| 022-S3RFAC | 026000 | 51,200 | 5 | 5,652 |
| 030-S3SM5 | 040000 | 49,152 | 15 | 5,219 |
| 044-S3IDPIT | 004000 | 46,080 | 0 | 5,126 |
| 053-S3SDPIT | 004000 | 46,080 | 0 | 5,126 |
| 070-S3SSM | 030000 | 36,864 | 24 | 4,080 |
| 071-S3SM | 030000 | 36,864 | 24 | 4,080 |
| 075-S3SXROU | 000000 | 33,792 | 22 | 4,493 |
| 110-S3SU110 | 000000 | 32,768 | 1 | 4,265 |
| 112-S3SU120 | 000000 | 32,768 | 1 | 4,244 |
| 074-S3SXMK | 102000 | 31,744 | 12 | 3,663 |
| 004-S3RTL | 030000 | 30,720 | 20 | 3,087 |
| 007-S3DMAC | 064000 | 28,672 | 22 | 2,997 |
| 014-S3ERRP | 030000 | 16,384 | 0 | 1,942 |
| 024-S3SSGT | 000000 | 16,384 | 0 | 2,485 |
| 027-S3ISGT | 000000 | 16,384 | 0 | 2,485 |
| 036-S3TAD | 110000 | 10,240 | 2 | 904 |
| 011-S3ERRL | 000000 | 8,192 | 0 | 1,536 |
| 100-S3SDNAM | 164000 | 6,144 | 0 | 616 |
| 046-S3S5PIT | 026000 | 5,120 | 0 | 430 |
| 040-S3FUDRT | 164000 | 4,096 | 0 | 345 |
| 072-S3SDMWD | 002000 | 4,096 | 1 | 905 |
| 073-S3IDMWD | 002000 | 4,096 | 1 | 905 |
| 126-S3SMTSE | 030000 | 4,096 | 0 | 589 |
| 045-S3ISYS | 144000 | 3,072 | 10 | 598 |
| 043-S3PATCH | 174000 | 2,048 | 0 | 272 |
| 060-S3SECOM | 026000 | 2,048 | 7 | 323 |
| 005-S3ERRS | 144000 | 1,024 | 2 | 314 |
| 031-S3SSPD | 164000 | 1,024 | 0 | 86 |
| 041-S3IMED | 026000 | 1,024 | 3 | 110 |

47 segments and the resident common code. Counts in each folder's `<SEG>.json`; each folder has its own round-1 README.

## Twins (same bytes and same base, within M06: md5 of every .bin, bases from load_images): not made again

| made | twin not made |
|---|---|
| 006-S3FS | 012-S3SFS |
| 017-S3SMPIT | 026-S3IMPIT |
| 020-S3SDT5 | 021-S3NMS5 |
| 030-S3SM5 | 062-S3SSM5 |
| 045-S3ISYS | 054-S3SSYS |
| 046-S3S5PIT | 050-S3I5PIT |
| 060-S3SECOM | 061-S3IECOM |
| 065-S3SIPIT | 066-S3IIPIT |
| 074-S3SXMK | 076-S3XMK (pack: S3XMSGP) |
| 075-S3SXROU | 077-S3XROU (pack: S3XMSGD) |
| 100-S3SDNAM | 101-S3DNAM |
| 102-S3SXMFI | 103-S3XMFI |
| 104-S3SNKSE | 105-S3INKSE |
| 106-S3SNKNA | 107-S3INKNA |
| 110-S3SU110 | 111-S3IU110 |
| 112-S3SU120 | 113-S3IU120 |
| 114-S3SERWC | 115-S3IERWC |
| 116-S3SERWD | 117-S3IERWD |
| 120-S3SPRMA | 121-S3IPRMA |
| 122-S3SEVMS (pack: S3SPWRS) | 123-S3IEVMS (pack: S3IPWRS) |
| 124-S3SBOPC | 125-S3IBOPC |
| 126-S3SMTSE | 127-S3IMTSE |

Not twins, though close: 044/053, 024/027, 070/071, 072/073 (different md5); each is made.

Two twins name another symbol table than the one made: 076-S3XMK and 103-S3XMFI name XMSG-SYMBOL-LIST in meta.json,
their twins 074 and 102 name SYMBOL-1-LIST. The texts made use 074's and 102's own table. Which table is right for
those words is not known (GUESS, NOT VALIDATED either way).

## Open by name

| item | why |
|---|---|
| 130-CFT, 131-SEG131, 132-CCT, 133-SEG133, 134-SNA3270, 135-XFTRAD, 136-FSASG | placement: the pack's table disagrees with the carve (above) |
| pointer cells that do not settle | none: no M06 walk names any |

## Checks

| check | result |
|---|---|
| each done image | as in the table heading |
| tool changes | none, so no L07/K05 regeneration and no probe run were needed |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | "100% tests passed, 0 tests failed out of 15"; the folder was deleted afterwards |

---

# 003-S3CP (round 1)

list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 030000 | carve `segments/003-S3CP.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 030000 (`agree: true`) |
| length | 53248 words, 030000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 001114 000064 002644 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1877 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 003-S3CP |
|---|---|
| words equal | **53248 of 53248** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 5867 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **17 / 17 / 0** |
| pieces / data pieces | 1865 / 1848 |
| `*` statements | 79 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 35 / 1842 |
| number word runs not reached | 4 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
