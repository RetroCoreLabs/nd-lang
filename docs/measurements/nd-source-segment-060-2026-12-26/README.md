# L07 segment 060-S3SECOM made from ND's own source as ONE NPL text (2026-12-26)

Question: can the whole segment 060 (2,048 words, 026000-031777) be rebuilt from ND's NPL source: one text = the
generated prelude + units U43 XC-P2-1, U44 XC-P2-2, U45 XC-P2-N500 (comments off, ND's names and structure kept), in
segment order, compiled once and assembled once, every word compared with the L07 carve?

## Answer

- **319 of 2,048 words equal** at their L07 address. The text compiles (2 npl errors, both U44's own, below) and
  assembles with no diagnostics, but from 026474 on every word is 65B words early: the CAMAC option block, which has
  no source, is 66 words in L07 and 1 word in ours.
- With the shifts taken out (each label group compared at its own distance, a view for finding causes, not the
  segment's count), **every different word has one of four causes** (table below). No other cause was found.
- 682 words (030526-031777) come after the last unit: L07 holds 0 there, our text writes nothing. `EEXCC=030526`
  (L07 SYMBOL-1-LIST) marks the end of the code in L07. No unit covers it, and it is not code.
- The real NPL-1896D wrote **the same MAC text, byte for byte**, as our npl for the first 1,684 lines (28,012 bytes) of
  its 1,699 lines. Its file ends inside U45's last routine (`LDA XR`), below. The real MAC made **the same BRF, byte
  for byte**, as our mac (`-B`, no library marks) from our MAC text.

## What is in the segment (L07 addresses)

| L07 range | Words | What | Source |
|---|---|---|---|
| 026000-026473 | 316 | U43 GETBIT .. CATEST | ND's XC-P2-1 |
| 026474-026560 | 66 (ours 1, `EXIT`) | CATEST/CARTTE CAMAC code | **none**: source is `*"CAMA ... *"` with no code (pilot 2) |
| 026561-027161 | 249 | U43 rest (PHLOG ..) | XC-P2-1 |
| 027162-030321 | 610 (ours 607) | U44 SET10 .. | XC-P2-2 |
| 030322-030525 | 132 (ours 127) | U45 5EMONICO .. | XC-P2-N500 |
| 030526-031777 | 682, all 0 | after `EEXCC` | none, not code |

Before U43 and between the units there is nothing in the segment. The build file (s3vs-4.symb lines 16128 and the
line after U45) gives `*PITST/` (PITST = 026000) before U43 and `*EEXCC=*` after U45; both are in the text.

## Words equal

At the L07 address (the result), by the unit that wrote the word at that address: U43 317/573, U44 2/605, U45 0/127,
no word of ours 0/743 (682 after EEXCC + 61 where the shifted text ended early). **Total 319/2048.**

| Per label group at its distance | U43 head | CAMAC block | U43 rest + U44 | U45 |
|---|---|---|---|---|
| rules only | 316/316 | 0/8 | 666/857 | 109/124 |
| with the 9CLO probe (below) | 316/316 | 0/8 | 668/857 | 109/124 |

## Causes of the different words (group view, with the probe)

| Cause | Where | Words | Class |
|---|---|---|---|
| CAMAC code: 66 words in L07, `EXIT` alone in ours | 026474 | 66, then a 65B shift of everything after it | **no source** (option block `*"CAMA`; L07 words hold DVTAB 113042/RTTAB 113022, pilot 2) |
| Pool cells with absolute addresses of labels after the CAMAC block (ours + 65B = L07) | U43 rest, U44 before 030075 | 14 | follows from the CAMAC shift |
| `*NNC54, CNVBYADR` in U44 (L07 030162: 154605 061052 156772, ours 1 word 000000) and its extra pool cell | U44 030075 on | 175 (26 P-relative references to the pool + 149 after) | **build-file macro**: no definition |
| `*CNVBYADR`, `*CNVWADR` in U45 (L07 154605 061020 156772 / 154606 065007 156773 and pool cell 052047) | U45 030462 on | 15 | build-file macro, as pilot 1 |
| 9CLO0 / 9CLO1: kernel-match's prelude says `DISP 4127` / `DISP 4130`, our npl refuses it (`ILL. DISP`, the same 2 errors in U44 alone) and writes `=*;0` words at 000000/000001 | U44 027406, 027413 (L07 004127, 004130) | 2 | **prelude declaration**. Probe `probe-9clo-edits.txt` (by hand, not a rule): `INTEGER 9CLO0/9CLO1` gives both words and 0 npl errors |

CNVBYADR / CNVWADR: they are MAC macros (`KILL-MACROS:DUMY` follows each build part in s3vs-4.symb; s3vs-4 lists the
forms as 3 words). Their definition is in no file of NDInsight. The only hit is `CNVBYADR=055034` in
`SINTRAN/ND500/swapper/N500-SYMBOLS.SYMB`. The floppy catalogue (`catalog/floppies.json`) has no file name with MACRO,
CNV or KILL-MAC. What the three words do: GUESS, NOT VALIDATED (`061052`/`061020`/`065007` look like `ADD I`/`SUB I`
through a pool cell).

## Joining the three preludes (segment.py)

- U43's 97 prelude lines, then every declaration of U44/U45 that no earlier line has, as new lines with `*` parts last.
  `km.apply_decls`/`_add_line` was not used for this: it adds a part after a line's last part, and when that part is a
  `*NAME=v` MAC part the new declaration becomes MAC text. Seen on the first run here (`ILL. OPERATION -5ACTI-` etc. in
  U45). In all_units.py: not checked whether it ever happened there.
- 2 names were declared twice with different texts: `*2BANK=174200` / `SYMBOL 2BANK=174200` and the same for LV11B. The
  SYMBOL form is kept (it writes the same MAC line `N=v`).
- 15 names lose their prelude declaration because a unit body declares them itself (5NPAR, BASEG, BDLBU, C5SEG,
  CABFU, CCDAD, CCTAC, CDADR, CDRIV, DILGU, SASEG, SDLBU, XDLFL, XDLXD, XDLYD; `kernel-match.unit_declared`).
- Seen on the way: `km.parse_listing` reads mac's listing in fixed columns. A work-file name longer than all_units'
  `unit-g.symb` (here first `unit-seg.symb`) overflows the 16-wide source column from MAC line 1000 on, and those rows
  are dropped with no message. segment.py uses the tag `s`.

## '*' lines: ND's or ours

| Where | Count | Whose |
|---|---|---|
| unit bodies (`*IOXT`, `*IRW LV10B DB`, `*"CAMA`, `*NNC54, CNVBYADR`, `*LDDTX`, `*)FILL`, ...) | 109 | **ND's**, in the source |
| `*PITST/`, `*EEXCC=*` | 2 | **ND's build file** (s3vs-4.symb), not a unit |
| prelude `*NAME=value` parts (LDATX 143300, ID13 33666, ...) | 35 | **ours**, generated by kernel-match from the L07 lists |

## What it would take to reach every word without assembler lines or INTEGER ARRAY word lists

1. The CAMAC code (66 words): the source or library that the `CAMA` mark loaded. Not in NDInsight. Until then these 66
   words have no source, and the 65B shift breaks every word after them.
2. The MAC macro definitions of CNVBYADR and CNVWADR (ND's build file before the units). Not found. With them our mac
   must also expand macros (not checked whether src/mac can).
3. A general rule for names like 9CLO0: the image's pool cell holds the list value, and the value does not fit a
   DISP. The probe shows `INTEGER` gives the words. The rule is not written yet.
4. Library marks: the real MAC, given one MAC text, uses no marks. Its BRF equals our mac without `-m`, not with all
   731 marks (`-m` BRF 5,788 bytes, no marks 3,612). How the L07 build set the marks (pass 1, the build session) is
   not measured.
5. The 682 zero words after EEXCC: nothing to make. Whether the build or the loader clears them is not checked.

## Real compiler and assembler

- **Real NPL-1896D**: `tools/oracle/npl-oracle.sh` (nd100x, pack `BIGDISK0-K-100.IMG` copy, NPL_TIMEOUT 400) on
  `060-S3SECOM.npl`. `real-npl-compile.log`: `- END OF COMPILATION`, `2 ERRORS DETECTED` (ours: the same 2). The script
  marked it status 3: NPL did not return to `@` by itself, and the script's `@EOF;` brought it back. Its MAC file
  `060-S3SECOM.real-npl.mac` is byte-equal to `060-S3SECOM.ours.mac` up to byte 28,012 and stops there. ours has 15
  more lines. Why the real file stops early: not looked into. GUESS, NOT VALIDATED: a file not flushed when the
  compile was ended by `@EOF;`.
- **Real MAC**: `ORACLE_MAC=2 tools/oracle/npl-oracle.sh` on our MAC text, with the 21 `-d` values written in front as
  `NAME=value` lines. `000000 DIAGNOSTICS` (`real-mac.log`). The BRF is byte-equal to our `mac -B` of the same text with
  no `-m` marks.
- **Ours**: `src/npl` and `src/mac` of the working tree (HEAD fbc11724a plus uncommitted files), Release, fresh build
  folder.

## Files

| File | What |
|---|---|
| `segment.py` | the run. It reuses all_units.run_unit/label_groups/compare, place.unit_lines/compile_unit/assemble/read_edits and kernel-match. New here: the prelude merge and the per-address compare |
| `060-S3SECOM.npl` | the one NPL text (144 prelude lines + 839 lines) |
| `060-S3SECOM.ours.mac`, `060-S3SECOM.real-npl.mac` | MAC text from our npl and from the real NPL-1896D |
| `result-rules.json`, `result-probe-9clo.json` | every different word, by address and by group, with its MAC line and unit |
| `probe-9clo-edits.txt` | the hand probe for 9CLO0/9CLO1 |
| `real-npl-compile.log`, `real-mac.log` | console text of the real compiler and the real assembler |

Command (WSL, from this folder):

    python3 -I segment.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07 \
      --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 \
      --prelude ../npl-kernel-match-2026-12-19/prelude-L07.json --npl NPL --mac MAC --work DIR --out RESULT.json \
      --segment 060-S3SECOM --units U43,U44,U45 --origin PITST --end EEXCC [--edits probe-9clo-edits.txt]
