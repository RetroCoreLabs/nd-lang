# Where each SINTRAN NPL unit sits in K05, L07 and M06 - first run, 2026-12-20

Question: for each NPL unit of the SINTRAN source, which segment or resident area of the released
K05, L07 and M06 holds its code, and at what address. This is a PLACEMENT, not a link: the
matcher (`npl-kernel-match-sample-2026-12-19.md`) links a routine only when every word is equal,
which few routines reach because each unit is compiled alone. Here a routine is placed when most of
the words that cannot depend on anything outside the unit are equal, in a long enough run.

## How it is done

Tool: `tools/npl/unit-map.py` (uses the compile and image functions of `tools/npl/kernel-match.py`).
Unit test: `tools/npl/test_unit_map.py` (ctest `npl_unit_map_unit`), made-up cases, seen failing
first. Inputs per version: the carved images (NDInsight `tools/sintran-segment-carver/versions/
<V>-VSX-500`: segments at their `load_address`, the resident common code at 0, as the matcher loads
them), the version's symbol lists and library marks (NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/<v>`), and
the same 70 units as the matcher (45 of the s3vs-4 listing, written `L`; 25 version J, written `J`).

1. Each unit is compiled as the matcher's third run compiles it: mode `symbol` (a stand-in name that
   SYMBOL-1-LIST has becomes `SYMBOL NAME=octal`), every library mark of the version set, a mark's
   stand-in left out. Assembled three times: at 0, at 10000B, and at 0 again with every SYMBOL-1-LIST
   value of a stand-in increased by 1.
2. A routine is one `SUBR ... RBUS` block: the words its lines emit, literal pool included.
3. Each word of a block gets a class:
   - **addr**: it moves by 10000B with the unit (an address in our assembly, the matcher's rule);
   - **outside**: not addr, but it changes when the outside values are increased by 1 (it depends on
     an outside name's value);
   - **gap**: an address in the block's range that no line of the block emitted (not compared);
   - **fixed**: anything else.
   Only fixed words are compared. An addr word that points inside its own block is also checked
   (the image word must be the same place moved with the block) and reported, not required.
   NOT recognised as outside words: words that use a name with no value in SYMBOL-1-LIST other than
   through an address (for example a library-mark name, undefined in our MAC). They count as fixed;
   they can only lower a score, never make a placement.
4. Search: every pair of consecutive fixed words of the block is looked up in every image (a pair
   found more than 400 times in one image is not used); the 40 starts with most pairs per image are
   scored. Score = fixed words equal / fixed words, and the longest run of equal fixed words.
5. A block is **placed by words** when at least 6 fixed words are equal, at least 75 % of its fixed
   words are equal, and the longest run is at least 4. If the best score is reached at two different
   addresses the block is **ambiguous** and not placed. The same words at the same address in
   several images are all listed.
6. A unit's place: the image holding most of its placed blocks, the range from the first to the last
   placed word there, and how many placed blocks follow source order (each higher than the one
   before).
7. Name anchors: a block's SUBR entry name (first 5 characters) that is a label of the unit, looked up
   in every symbol list of the version except LIBRARY-MARKS (a name with more than one value in a
   list is left out of that list). Counted once per list that has the name. When the label lies in a
   placed block, the address the words give is compared with the list value (agree / disagree);
   otherwise it is "name only".

Class of a unit: **words** (at least one block placed by words), **name only** (no block placed, at
least one entry name has a list value; the address is known, the segment is not), **not found**
(neither).

## Summary

| | K05 | L07 | M06 |
|---|---|---|---|
| units | 70 | 70 | 70 |
| placed by words | 23 | 27 | 27 |
| name only | 25 | 24 | 24 |
| not found | 22 | 19 | 19 |
| routines (SUBR blocks), all units | 1011 | 1011 | 1011 |
| routines that emit words with the version's marks | 604 | 615 | 622 |
| routines placed by words | 49 | 67 | 67 |
| routines ambiguous (same best score at two addresses) | 2 | 9 | 9 |
| words in placed routines | 1994 | 2767 | 2767 |
| name anchors: words and list agree | 55 | 93 | 93 |
| name anchors: words and list disagree | 11 | 23 | 20 |

Checks against the matcher's proved links (all words equal): MONTH, K05 resident 014062 - U44's
block placed at 014061 (the block starts one word before the label), and the list value agrees;
MSAMP, L07 126022 - U23 placed in 017-S3SMPIT range 126000-130321, the same address the matcher
found in 026-S3IMPIT (both images hold the same words there).

What the tables show, read from the JSON:

- Most placed units are found in two images at the same address: 016-S3SRPIT and 025-S3IRPIT,
  017-S3SMPIT and 026-S3IMPIT, 065-S3SIPIT and 066-S3IIPIT, 060-S3SECOM and 061-S3IECOM,
  046-S3S5PIT and 050-S3I5PIT. The tool names the first by name order. Compared word by word (next
  section), only 016-S3SRPIT and 025-S3IRPIT differ, and no placed routine lies over a differing
  word, so for every unit placed in a pair the words do not pick one image of the pair. NOT CHECKED:
  what each pair is.
- XC-P2-2 (U44): K05 resident 014061-014106; L07 and M06 060-S3SECOM 027306 / 027317. XC-P2-1 (U43):
  K05 017-S3SMPIT 030155; L07 and M06 060-S3SECOM 026451. So these two moved out of the place they had
  in K05.
- The resident area holds CC-P2-COMMON (U03) and CC-P2-N500 (U04) in every version.

## The image pairs, word by word

Every pair of images that hold the same placed routine at the same address, compared where both are
loaded (`image_pairs` in each JSON, with every differing address):

| Pair | K05: words compared, differ | L07 | M06 |
|---|---|---|---|
| 016-S3SRPIT / 025-S3IRPIT | 54272, 165 | 52224, 178 | 52224, 248 |
| 017-S3SMPIT / 026-S3IMPIT | 54272, 0 | 52224, 0 | 52224, 0 |
| 065-S3SIPIT / 066-S3IIPIT | not named (no unit placed there) | 52224, 0 | 52224, 0 |
| 060-S3SECOM / 061-S3IECOM | not named | 2048, 0 | 2048, 0 |
| 046-S3S5PIT / 050-S3I5PIT | 5120, 0 | 5120, 0 | 5120, 0 |

Where 016-S3SRPIT and 025-S3IRPIT differ: K05 132010-134176, L07 136743-141264, M06 140550-144043
(first and last differing word; inside that span mostly single words, 164, 177 and 247 runs).

Which image a unit's words pick: for each routine placed in more than one image, the fixed words
where those images differ are compared with ours (`image_pick` per unit, `pick` per routine). Result,
all three versions: 0 placed routines lie over a differing fixed word. The highest placed word in
016-S3SRPIT is 103201 (K05), 134454 (L07), 135474 (M06), below the differing span. So the words do
not choose between the two images of any pair; for the identical pairs no words can.

## Disagreements between words and name

Two kinds (every row is in the JSON, `anchors.disagreements`):

- **The name is from another list**: ZBGET, ZBINI, ZBREL, ZCRAS (XMSG-SYMBOL-LIST), Z2PHY, Z2USR,
  ZXS12, ZXS13 (XMSG-SYMBOL-LIST), MSG (N500-SYMBOLS, N5000-SYMBOLS). The words place the block in
  016-S3SRPIT or the resident area; the list gives another value, from 2674B (MSG, M06 N500-SYMBOLS) to more than 100000B (Z2PHY, L07) away. Whether those lists
  describe another program with its own names is NOT CHECKED.
- **A few words off inside a placed block**, in SYMBOL-2-LIST: CXRES (4), DMLPC (21B), BUSEX (113B),
  MODIN/MODI1 (4), MODUT (-1), X2118 (2), ERRMO (1), CHPO (5), L3STD (1), CARTT/CATES. The block's best
  alignment is not the entry's real address: our compile emits a different number of words before
  the label than the real build did. ERRMO shows it: the same routine from the version J unit (J07)
  is placed one word lower (056226 in K05), at the list value.

## Not placed, and why

| | K05 | L07 | M06 |
|---|---|---|---|
| units with no SUBR block (data, declarations, e.g. U01 0.SIN-GEN, U05 DP-P2-VARIABLES) | 13 | 13 | 13 |
| units whose blocks emit no words with the version's marks | 7 | 5 | 3 |
| units whose blocks emit words, none placed | 27 | 25 | 27 |

For a block with words that is not placed, either no pair of its fixed words occurs in any image
(no start proposed), or the best start fails the rule. The words that differ are the matcher's open
problem: units compiled alone, pass-1 declarations missing, jump forms that depend on earlier units,
and the kind of each outside name not known. A "name only" unit has the address of its entries
from the lists, but not the segment: many segments load at the same addresses. NOT DONE: a check
of the image words at a name-only address.

## Files

- `npl-unit-map-2026-12-20/unit-map-K05.json`, `unit-map-L07.json`, `unit-map-M06.json` (about 530 KB
  each): per unit the class, place, counts and anchors; per block its lines, names, word classes,
  score and the images and starts (up to 6) of the best placement; `image_pairs` (every pair word by
  word, differing ranges) and `image_pick`.

Made with:

    python3 -I tools/npl/unit-map.py --npl <build>/npl --mac <build>/src/mac/mac --version <v> \
      --carve <NDInsight>/tools/sintran-segment-carver/versions/<V>-VSX-500 \
      --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v> \
      --units L:<units>:<NDInsight>/SINTRAN/NPL-SOURCE/NPL \
      --units J:<junits>:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL-CLEAN \
      --work <scratch> -o unit-map-<v>.json

Each run took 70-95 s.

## Per-version tables

"same words also in" lists the other images that hold the same placed words at the same addresses.
Name anchors count one per list that has the name.

### K05

| Unit | Source file (version) | Image | Address range | Routines placed / routines | Fixed words equal | Class | Name anchors agree / disagree / name only |
|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U02 | 5P-P2-MON60.NPL (L) | 046-S3S5PIT (same words also in 050-S3I5PIT) | 026100-026113 | 1 / 42 | 100.0 % | words | 1 / 0 / 4 |
| U03 | CC-P2-COMMON.NPL (L) | resident: SINTRAN-DATA_commoncode | 020313-022244 | 7 / 38 | 92.1 % | words | 9 / 2 / 44 |
| U04 | CC-P2-N500.NPL (L) | resident: SINTRAN-DATA_commoncode | 023553-023564 | 1 / 26 | 100.0 % | words | 2 / 0 / 49 |
| U05 | DP-P2-VARIABLES.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U06 | IP-P2-1.NPL (L) | - | - | 0 / 7 | - | name only | 0 / 0 / 23 |
| U07 | IP-P2-DISK-LOGG.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 2 |
| U08 | IP-P2-DISK-START.NPL (L) | - | - | 0 / 11 | - | name only | 0 / 0 / 9 |
| U09 | IP-P2-SCSI-DISK.NPL (L) | - | - | 0 / 8 | - | name only | 0 / 0 / 8 |
| U10 | IP-P2-SCSI-DRIV.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 3 |
| U11 | IP-P2-SCSI-MAGTP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U12 | IP-P2-SCSI-OPDI.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U13 | IP-P2-SEGADM.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 120144-120413 | 2 / 24 | 81.7 % | words | 4 / 0 / 43 |
| U14 | MP-P2-1.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 036542-036666 | 1 / 26 | 91.2 % | words | 1 / 1 / 37 |
| U15 | MP-P2-2.NPL (L) | - | - | 0 / 5 | - | not found | 0 / 0 / 0 |
| U16 | MP-P2-DIMIR.NPL (L) | - | - | 0 / 21 | - | not found | 0 / 0 / 0 |
| U17 | MP-P2-DISK-START.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 5 |
| U18 | MP-P2-HASP-ETC.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 055512-060654 | 2 / 5 | 86.5 % | words | 1 / 3 / 6 |
| U19 | MP-P2-HDLC-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 062246-062265 | 1 / 8 | 88.9 % | words | 1 / 0 / 23 |
| U20 | MP-P2-N500.NPL (L) | - | - | 0 / 48 | - | name only | 0 / 0 / 73 |
| U21 | MP-P2-PERF-CODE.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 076552-102143 | 3 / 40 | 90.2 % | words | 3 / 0 / 32 |
| U22 | MP-P2-PERF-DATA.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U23 | MP-P2-PERF-SAMP.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 102424-102443 | 1 / 26 | 81.8 % | words | 1 / 0 / 45 |
| U24 | MP-P2-PIOC-DRIV.NPL (L) | - | - | 0 / 3 | - | not found | 0 / 0 / 0 |
| U25 | MP-P2-TAD.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 050205-050231 | 1 / 21 | 90.0 % | words | 1 / 0 / 24 |
| U26 | MP-P2-TERM-DRIV.NPL (L) | - | - | 0 / 55 | - | name only | 0 / 0 / 73 |
| U27 | MP-P2-X21-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 066605-066706 | 3 / 21 | 95.9 % | words | 2 / 1 / 42 |
| U28 | PH-P2-CONFG-TAB.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U29 | PH-P2-MEMTOF.NPL (L) | - | - | 0 / 9 | - | not found | 0 / 0 / 0 |
| U30 | PH-P2-OPPSTART.NPL (L) | - | - | 0 / 25 | - | name only | 0 / 0 / 20 |
| U31 | PH-P2-RESTART.NPL (L) | - | - | 0 / 5 | - | name only | 0 / 0 / 7 |
| U32 | PH-P2-START-BASE.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U33 | RP-P2-1.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 056227-056262 | 1 / 24 | 96.0 % | words | 0 / 1 / 3 |
| U34 | RP-P2-ACCRT.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 5 |
| U35 | RP-P2-CONFG.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 072726-073110 | 1 / 1 | 77.4 % | words | 0 / 0 / 1 |
| U36 | RP-P2-MON-ADP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U37 | RP-P2-MONCALLS.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 067410-071146 | 4 / 41 | 84.2 % | words | 6 / 1 / 22 |
| U38 | RP-P2-MSYSU.NPL (L) | - | - | 0 / 15 | - | not found | 0 / 0 / 0 |
| U39 | RP-P2-N500.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 12 |
| U40 | RP-P2-PIOC.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 101050-102326 | 6 / 22 | 87.7 % | words | 8 / 1 / 23 |
| U41 | RP-P2-SEGADM.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 054761-055765 | 3 / 16 | 85.9 % | words | 4 / 0 / 32 |
| U42 | RP-P2-TAD.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 102460-103201 | 4 / 48 | 87.6 % | words | 4 / 0 / 46 |
| U43 | XC-P2-1.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 030155-030202 | 1 / 15 | 100.0 % | words | 1 / 0 / 17 |
| U44 | XC-P2-2.NPL (L) | resident: SINTRAN-DATA_commoncode | 014061-014106 | 1 / 5 | 95.5 % | words | 2 / 0 / 11 |
| U45 | XC-P2-N500.NPL (L) | - | - | 0 / 3 | - | name only | 0 / 0 / 4 |
| J01 | 01-SIN1-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J02 | 02-SIN2-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J03 | 03-SIN3-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J04 | 04-SIN4-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J05 | 05-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J06 | 06-COS-TAD-RES-CODE.NPL (J) | - | - | 0 / 30 | - | name only | 0 / 0 / 16 |
| J07 | 07-SINB-X.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 056226-056262 | 1 / 36 | 100.0 % | words | 1 / 0 / 4 |
| J08 | 08-CDR1.NPL (J) | - | - | 0 / 8 | - | name only | 0 / 0 / 17 |
| J09 | 09-CDR2.NPL (J) | - | - | 0 / 24 | - | name only | 0 / 0 / 15 |
| J10 | 10-XMSG-SYSTABS.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J11 | 11-CDR3.NPL (J) | - | - | 0 / 12 | - | name only | 0 / 0 / 1 |
| J12 | 12-EX-MRES-SINA.NPL (J) | - | - | 0 / 34 | - | name only | 0 / 0 / 19 |
| J13 | 13-MRES-SINI.NPL (J) | - | - | 0 / 21 | - | not found | 0 / 0 / 0 |
| J14 | 14-MRES-SEGADM.NPL (J) | - | - | 0 / 20 | - | name only | 0 / 0 / 2 |
| J15 | 15-ND500-DRIVER-1.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J16 | 16-MRES-CDR1.NPL (J) | - | - | 0 / 2 | - | name only | 0 / 0 / 6 |
| J17 | 17-MRES-CDR2.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 070706-070725 | 1 / 13 | 100.0 % | words | 1 / 0 / 18 |
| J18 | 18-MRES-CDR3.NPL (J) | - | - | 0 / 12 | - | not found | 0 / 0 / 0 |
| J19 | 19-MRES-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J20 | 20-COS-TAD-POF-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 103106-103201 | 2 / 43 | 92.5 % | words | 2 / 0 / 43 |
| J21 | 21-BUFFERS.NPL (J) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| J22 | 22-WINCHESTER-RES.NPL (J) | - | - | 0 / 1 | - | not found | 0 / 0 / 0 |
| J23 | 23-WINCHESTER-POF.NPL (J) | - | - | 0 / 8 | - | not found | 0 / 0 / 0 |
| J24 | 24-SYMBOLIC-DEBUGGER.NPL (J) | - | - | 0 / 35 | - | name only | 0 / 0 / 1 |
| J25 | 25-PIT3-PIT0-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 101265-101304 | 1 / 19 | 75.0 % | words | 0 / 1 / 19 |

### L07

| Unit | Source file (version) | Image | Address range | Routines placed / routines | Fixed words equal | Class | Name anchors agree / disagree / name only |
|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U02 | 5P-P2-MON60.NPL (L) | 046-S3S5PIT (same words also in 050-S3I5PIT) | 026100-026113 | 1 / 42 | 100.0 % | words | 1 / 0 / 4 |
| U03 | CC-P2-COMMON.NPL (L) | resident: SINTRAN-DATA_commoncode | 017753-021657 | 8 / 38 | 90.2 % | words | 12 / 6 / 43 |
| U04 | CC-P2-N500.NPL (L) | resident: SINTRAN-DATA_commoncode | 022503-023316 | 3 / 26 | 92.7 % | words | 10 / 1 / 36 |
| U05 | DP-P2-VARIABLES.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U06 | IP-P2-1.NPL (L) | - | - | 0 / 7 | - | name only | 0 / 0 / 23 |
| U07 | IP-P2-DISK-LOGG.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 2 |
| U08 | IP-P2-DISK-START.NPL (L) | - | - | 0 / 11 | - | name only | 0 / 0 / 18 |
| U09 | IP-P2-SCSI-DISK.NPL (L) | 065-S3SIPIT (same words also in 066-S3IIPIT) | 056553-056600 | 1 / 8 | 100.0 % | words | 2 / 0 / 6 |
| U10 | IP-P2-SCSI-DRIV.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 3 |
| U11 | IP-P2-SCSI-MAGTP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U12 | IP-P2-SCSI-OPDI.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U13 | IP-P2-SEGADM.NPL (L) | 065-S3SIPIT (same words also in 066-S3IIPIT) | 034000-040421 | 4 / 24 | 79.8 % | words | 10 / 0 / 37 |
| U14 | MP-P2-1.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 050716-054757 | 2 / 26 | 91.8 % | words | 2 / 1 / 37 |
| U15 | MP-P2-2.NPL (L) | - | - | 0 / 5 | - | not found | 0 / 0 / 0 |
| U16 | MP-P2-DIMIR.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 151131-151140 | 1 / 21 | 100.0 % | words | 1 / 0 / 32 |
| U17 | MP-P2-DISK-START.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 14 |
| U18 | MP-P2-HASP-ETC.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 101326-103545 | 2 / 5 | 86.5 % | words | 1 / 3 / 6 |
| U19 | MP-P2-HDLC-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 104016-104035 | 1 / 8 | 88.9 % | words | 1 / 0 / 23 |
| U20 | MP-P2-N500.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 135361-135512 | 2 / 48 | 83.6 % | words | 2 / 0 / 70 |
| U21 | MP-P2-PERF-CODE.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 120367-125534 | 5 / 40 | 92.4 % | words | 5 / 0 / 41 |
| U22 | MP-P2-PERF-DATA.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U23 | MP-P2-PERF-SAMP.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 126000-130321 | 3 / 26 | 86.1 % | words | 7 / 0 / 49 |
| U24 | MP-P2-PIOC-DRIV.NPL (L) | - | - | 0 / 3 | - | not found | 0 / 0 / 0 |
| U25 | MP-P2-TAD.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 075242-075266 | 1 / 21 | 90.0 % | words | 1 / 0 / 27 |
| U26 | MP-P2-TERM-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 070523-070672 | 1 / 55 | 81.2 % | words | 1 / 0 / 80 |
| U27 | MP-P2-X21-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 110354-110455 | 3 / 21 | 95.9 % | words | 2 / 1 / 42 |
| U28 | PH-P2-CONFG-TAB.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U29 | PH-P2-MEMTOF.NPL (L) | - | - | 0 / 9 | - | name only | 0 / 0 / 7 |
| U30 | PH-P2-OPPSTART.NPL (L) | - | - | 0 / 25 | - | name only | 0 / 0 / 22 |
| U31 | PH-P2-RESTART.NPL (L) | - | - | 0 / 5 | - | name only | 0 / 0 / 9 |
| U32 | PH-P2-START-BASE.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U33 | RP-P2-1.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 071777-072032 | 1 / 24 | 96.0 % | words | 0 / 1 / 3 |
| U34 | RP-P2-ACCRT.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 5 |
| U35 | RP-P2-CONFG.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U36 | RP-P2-MON-ADP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U37 | RP-P2-MONCALLS.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 101703-103614 | 4 / 41 | 84.2 % | words | 6 / 5 / 23 |
| U38 | RP-P2-MSYSU.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 134427-134454 | 1 / 15 | 100.0 % | words | 3 / 0 / 14 |
| U39 | RP-P2-N500.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 12 |
| U40 | RP-P2-PIOC.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 114437-115716 | 6 / 22 | 87.7 % | words | 8 / 1 / 23 |
| U41 | RP-P2-SEGADM.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 070530-071534 | 3 / 16 | 85.9 % | words | 4 / 0 / 32 |
| U42 | RP-P2-TAD.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 116064-116605 | 5 / 48 | 84.7 % | words | 5 / 0 / 51 |
| U43 | XC-P2-1.NPL (L) | 060-S3SECOM (same words also in 061-S3IECOM) | 026451-027161 | 3 / 15 | 94.0 % | words | 3 / 2 / 23 |
| U44 | XC-P2-2.NPL (L) | 060-S3SECOM (same words also in 061-S3IECOM) | 027306-027333 | 1 / 5 | 95.5 % | words | 2 / 0 / 13 |
| U45 | XC-P2-N500.NPL (L) | - | - | 0 / 3 | - | name only | 0 / 0 / 4 |
| J01 | 01-SIN1-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J02 | 02-SIN2-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J03 | 03-SIN3-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J04 | 04-SIN4-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J05 | 05-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J06 | 06-COS-TAD-RES-CODE.NPL (J) | - | - | 0 / 30 | - | name only | 0 / 0 / 16 |
| J07 | 07-SINB-X.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 071776-072032 | 1 / 36 | 100.0 % | words | 1 / 0 / 4 |
| J08 | 08-CDR1.NPL (J) | - | - | 0 / 8 | - | name only | 0 / 0 / 17 |
| J09 | 09-CDR2.NPL (J) | - | - | 0 / 24 | - | name only | 0 / 0 / 14 |
| J10 | 10-XMSG-SYSTABS.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J11 | 11-CDR3.NPL (J) | - | - | 0 / 12 | - | name only | 0 / 0 / 3 |
| J12 | 12-EX-MRES-SINA.NPL (J) | - | - | 0 / 34 | - | name only | 0 / 0 / 19 |
| J13 | 13-MRES-SINI.NPL (J) | - | - | 0 / 21 | - | not found | 0 / 0 / 0 |
| J14 | 14-MRES-SEGADM.NPL (J) | - | - | 0 / 20 | - | name only | 0 / 0 / 2 |
| J15 | 15-ND500-DRIVER-1.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J16 | 16-MRES-CDR1.NPL (J) | - | - | 0 / 2 | - | name only | 0 / 0 / 6 |
| J17 | 17-MRES-CDR2.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 103354-103373 | 1 / 13 | 100.0 % | words | 1 / 1 / 18 |
| J18 | 18-MRES-CDR3.NPL (J) | - | - | 0 / 12 | - | not found | 0 / 0 / 0 |
| J19 | 19-MRES-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J20 | 20-COS-TAD-POF-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 116512-116605 | 2 / 43 | 92.5 % | words | 2 / 0 / 42 |
| J21 | 21-BUFFERS.NPL (J) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| J22 | 22-WINCHESTER-RES.NPL (J) | - | - | 0 / 1 | - | not found | 0 / 0 / 0 |
| J23 | 23-WINCHESTER-POF.NPL (J) | - | - | 0 / 8 | - | not found | 0 / 0 / 0 |
| J24 | 24-SYMBOLIC-DEBUGGER.NPL (J) | - | - | 0 / 35 | - | name only | 0 / 0 / 1 |
| J25 | 25-PIT3-PIT0-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 114654-114673 | 1 / 19 | 75.0 % | words | 0 / 1 / 19 |

### M06

| Unit | Source file (version) | Image | Address range | Routines placed / routines | Fixed words equal | Class | Name anchors agree / disagree / name only |
|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U02 | 5P-P2-MON60.NPL (L) | 046-S3S5PIT (same words also in 050-S3I5PIT) | 026100-026113 | 1 / 42 | 100.0 % | words | 1 / 0 / 4 |
| U03 | CC-P2-COMMON.NPL (L) | resident: SINTRAN-M-DATA_commoncode | 021515-023337 | 8 / 38 | 90.2 % | words | 12 / 2 / 41 |
| U04 | CC-P2-N500.NPL (L) | resident: SINTRAN-M-DATA_commoncode | 024141-024754 | 3 / 26 | 92.7 % | words | 10 / 1 / 36 |
| U05 | DP-P2-VARIABLES.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U06 | IP-P2-1.NPL (L) | - | - | 0 / 7 | - | name only | 0 / 0 / 23 |
| U07 | IP-P2-DISK-LOGG.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 2 |
| U08 | IP-P2-DISK-START.NPL (L) | - | - | 0 / 11 | - | name only | 0 / 0 / 18 |
| U09 | IP-P2-SCSI-DISK.NPL (L) | 065-S3SIPIT (same words also in 066-S3IIPIT) | 056234-056261 | 1 / 8 | 100.0 % | words | 2 / 0 / 6 |
| U10 | IP-P2-SCSI-DRIV.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 3 |
| U11 | IP-P2-SCSI-MAGTP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U12 | IP-P2-SCSI-OPDI.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U13 | IP-P2-SEGADM.NPL (L) | 065-S3SIPIT (same words also in 066-S3IIPIT) | 034000-040421 | 4 / 24 | 79.8 % | words | 10 / 0 / 38 |
| U14 | MP-P2-1.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 051314-055233 | 2 / 26 | 91.8 % | words | 2 / 1 / 37 |
| U15 | MP-P2-2.NPL (L) | - | - | 0 / 5 | - | not found | 0 / 0 / 0 |
| U16 | MP-P2-DIMIR.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 153446-153455 | 1 / 21 | 100.0 % | words | 1 / 0 / 32 |
| U17 | MP-P2-DISK-START.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 14 |
| U18 | MP-P2-HASP-ETC.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 102304-104523 | 2 / 5 | 86.5 % | words | 1 / 3 / 6 |
| U19 | MP-P2-HDLC-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 104774-105013 | 1 / 8 | 88.9 % | words | 1 / 0 / 23 |
| U20 | MP-P2-N500.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 136252-136403 | 2 / 48 | 83.6 % | words | 2 / 0 / 70 |
| U21 | MP-P2-PERF-CODE.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 121156-126334 | 5 / 40 | 92.4 % | words | 5 / 0 / 41 |
| U22 | MP-P2-PERF-DATA.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U23 | MP-P2-PERF-SAMP.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 126601-131126 | 3 / 26 | 86.1 % | words | 7 / 0 / 49 |
| U24 | MP-P2-PIOC-DRIV.NPL (L) | - | - | 0 / 3 | - | not found | 0 / 0 / 0 |
| U25 | MP-P2-TAD.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 076212-076236 | 1 / 21 | 90.0 % | words | 1 / 0 / 27 |
| U26 | MP-P2-TERM-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 070731-071100 | 1 / 55 | 81.2 % | words | 1 / 0 / 78 |
| U27 | MP-P2-X21-DRIV.NPL (L) | 017-S3SMPIT (same words also in 026-S3IMPIT) | 111332-111433 | 3 / 21 | 95.9 % | words | 2 / 1 / 42 |
| U28 | PH-P2-CONFG-TAB.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U29 | PH-P2-MEMTOF.NPL (L) | - | - | 0 / 9 | - | name only | 0 / 0 / 7 |
| U30 | PH-P2-OPPSTART.NPL (L) | - | - | 0 / 25 | - | name only | 0 / 0 / 22 |
| U31 | PH-P2-RESTART.NPL (L) | - | - | 0 / 5 | - | name only | 0 / 0 / 10 |
| U32 | PH-P2-START-BASE.NPL (L) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| U33 | RP-P2-1.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 073076-073131 | 1 / 24 | 96.0 % | words | 0 / 1 / 4 |
| U34 | RP-P2-ACCRT.NPL (L) | - | - | 0 / 2 | - | name only | 0 / 0 / 5 |
| U35 | RP-P2-CONFG.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U36 | RP-P2-MON-ADP.NPL (L) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| U37 | RP-P2-MONCALLS.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 102455-104364 | 4 / 41 | 84.2 % | words | 6 / 6 / 26 |
| U38 | RP-P2-MSYSU.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 135447-135474 | 1 / 15 | 100.0 % | words | 3 / 0 / 14 |
| U39 | RP-P2-N500.NPL (L) | - | - | 0 / 10 | - | name only | 0 / 0 / 12 |
| U40 | RP-P2-PIOC.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 115170-116447 | 6 / 22 | 87.7 % | words | 8 / 1 / 23 |
| U41 | RP-P2-SEGADM.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 071627-072633 | 3 / 16 | 85.9 % | words | 4 / 0 / 36 |
| U42 | RP-P2-TAD.NPL (L) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 116615-117336 | 5 / 48 | 84.7 % | words | 5 / 0 / 51 |
| U43 | XC-P2-1.NPL (L) | 060-S3SECOM (same words also in 061-S3IECOM) | 026451-027074 | 3 / 15 | 94.0 % | words | 3 / 2 / 23 |
| U44 | XC-P2-2.NPL (L) | 060-S3SECOM (same words also in 061-S3IECOM) | 027317-027344 | 1 / 5 | 95.5 % | words | 2 / 0 / 13 |
| U45 | XC-P2-N500.NPL (L) | - | - | 0 / 3 | - | name only | 0 / 0 / 4 |
| J01 | 01-SIN1-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J02 | 02-SIN2-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J03 | 03-SIN3-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J04 | 04-SIN4-GEN.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J05 | 05-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J06 | 06-COS-TAD-RES-CODE.NPL (J) | - | - | 0 / 30 | - | name only | 0 / 0 / 16 |
| J07 | 07-SINB-X.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 073075-073131 | 1 / 36 | 100.0 % | words | 1 / 0 / 5 |
| J08 | 08-CDR1.NPL (J) | - | - | 0 / 8 | - | name only | 0 / 0 / 18 |
| J09 | 09-CDR2.NPL (J) | - | - | 0 / 24 | - | name only | 0 / 0 / 16 |
| J10 | 10-XMSG-SYSTABS.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J11 | 11-CDR3.NPL (J) | - | - | 0 / 12 | - | name only | 0 / 0 / 1 |
| J12 | 12-EX-MRES-SINA.NPL (J) | - | - | 0 / 34 | - | name only | 0 / 0 / 17 |
| J13 | 13-MRES-SINI.NPL (J) | - | - | 0 / 21 | - | not found | 0 / 0 / 0 |
| J14 | 14-MRES-SEGADM.NPL (J) | - | - | 0 / 20 | - | name only | 0 / 0 / 2 |
| J15 | 15-ND500-DRIVER-1.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J16 | 16-MRES-CDR1.NPL (J) | - | - | 0 / 2 | - | name only | 0 / 0 / 6 |
| J17 | 17-MRES-CDR2.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 104124-104143 | 1 / 13 | 100.0 % | words | 1 / 1 / 18 |
| J18 | 18-MRES-CDR3.NPL (J) | - | - | 0 / 12 | - | not found | 0 / 0 / 0 |
| J19 | 19-MRES-SSCOM.NPL (J) | - | - | 0 / 0 | - | not found | 0 / 0 / 0 |
| J20 | 20-COS-TAD-POF-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 117243-117336 | 2 / 43 | 92.5 % | words | 2 / 0 / 42 |
| J21 | 21-BUFFERS.NPL (J) | - | - | 0 / 1 | - | name only | 0 / 0 / 1 |
| J22 | 22-WINCHESTER-RES.NPL (J) | - | - | 0 / 1 | - | not found | 0 / 0 / 0 |
| J23 | 23-WINCHESTER-POF.NPL (J) | - | - | 0 / 8 | - | not found | 0 / 0 / 0 |
| J24 | 24-SYMBOLIC-DEBUGGER.NPL (J) | - | - | 0 / 35 | - | name only | 0 / 0 / 1 |
| J25 | 25-PIT3-PIT0-CODE.NPL (J) | 016-S3SRPIT (same words also in 025-S3IRPIT) | 115405-115424 | 1 / 19 | 75.0 % | words | 0 / 1 / 19 |

