# Our decompiled NPL texts against ND's own NPL source, 2026-12-26

Question (owner rule 2026-12-25): is a decompiled text real NPL with the same structure as ND's original source, not
a word list that gives the same binary? This page is the first measurement with the tool made for that question.

**Answer: no, not yet.** Where our L07 texts and ND's source have a routine of the same name, the routines are on
average 18% alike as token sequences (weighted by the size of the source routine). Only 2 of 126 routines are 90% or
more alike.

## What was compared

- **ND's source:** the 45 files `SINTRAN/NPL-SOURCE/NPL/*.NPL` in the NDInsight repository, commit `0874986b`
  (2025-11-06, no local changes). That folder's README measures it as SINTRAN III version L, closest to level L07, but
  made with other options than the L07 system. So a part of every difference below can be the version, not our text;
  how large a part is not measured.
- **Our texts:** every `docs/measurements/npl-segment-*/*.npl` of L07 (folders without a K05- or M06- prefix): 53
  texts, at nd-lang commit `65752e596`. The K05 and M06 texts were not run (the source is version L).
- **Tool:** `tools/npl/npl-wash.py` (tests `tools/npl/test_npl_wash.py`, CTest `npl_wash_unit`).

Command:

    python3 -I tools/npl/npl-wash.py compare --source <NDInsight>/SINTRAN/NPL-SOURCE/NPL --ours docs/measurements/npl-segment-*/*.npl --json OUT --rows

## How the tool counts

- **Wash** (both sides): parity bit, CR and the six-digit address column off; `%` comment to the end of the line off
  (not when the `%` is the character of a `#` constant); blanks folded; one statement a line (split at `;`); a label on
  a line of its own; a `*` statement is a MAC line to the end of the line. `python3 -I tools/npl/npl-wash.py wash FILE`
  writes the washed text of one file.
- **Routine:** in ND's source a routine runs from a label named in its block's SUBR line to the next such label or the
  RBUS. Our texts name every label in SUBR, so ours is cut only at a label whose first five characters are a routine
  name of ND's source; our other labels stay inside the routine. Ours also ends at RBUS: our texts often close a block
  with RBUS and put data after it, so then only the first piece of our routine is counted.
- **Similarity:** how alike the two token lists are (Python difflib ratio, 1 = the same), names cut to five characters
  on both sides first.
- **Name agreement:** of the names a source routine uses (five characters, NPL words and registers left out), how many
  also stand in our routine.
- **Word lists:** statements `INTEGER ARRAY name:=(...)`. **MAC lines:** statements that start with `*`. Both are
  counted in ND's routine too, since ND's source has MAC lines of its own.

## Per text

Texts not in the table (49 of 53) have no routine of the same name as a routine of ND's source: the source has no P2
unit for those segments (`NPL-COVERAGE-AND-GAPS.md` section 3: S3FS, S3CP and the other segments are missing there).

| Our text | Routines matched | Similarity (weighted) | 90% or more alike | Under 50% | Statements ours / source | Word lists ours / source | MAC lines ours / source | Names found / in source |
|---|---|---|---|---|---|---|---|---|
| resident SINTRAN-DATA_commoncode | 122 | 0.18 | 2 | 81 | 1980 / 3206 | 52 / 2 | 625 / 457 | 232 / 1779 (13%) |
| 076-S3XMK | 2 (ZBGET, ZBREL) | 0.36 | 0 | 2 | 185 / 70 | 0 / 0 | 33 / 16 | 9 / 35 |
| 025-S3IRPIT | 1 (MOVITO) | 0.60 | 0 | 0 | 14 / 9 | 0 / 0 | 1 / 0 | 2 / 10 |
| 006-S3FS | 1 (STAPROC) | 0.00 | 0 | 1 | 22 / 0 | 16 / 0 | 0 / 0 | 0 / 0 |

The 006-S3FS row is a name clash, not a match: STAPROC in ND's source (`MP-P2-N500.NPL`) has no statements of its
own before the next entry label, and our STAPR in S3FS is 22 statements, 16 of them word lists.

## The resident text in more detail

How alike the 122 routines are:

| Similarity | Routines |
|---|---|
| 90% or more | 2 (OKMONICO 1.00, LAMEENABL 0.91) |
| 70-89% | 12 |
| 50-69% | 27 |
| 20-49% | 44 |
| under 20% | 37 |

- Source files the matched routines are in: CC-P2-COMMON 39, CC-P2-N500 31, IP-P2-SEGADM 13, MP-P2-TAD 8,
  PH-P2-OPPSTART 8, PH-P2-MEMTOF 5, RP-P2-MONCALLS 5, and 9 more files with 1 or 2 each.
- 21 of our routines carry word lists where ND's has almost none (52 against 2 in all).
- 65 of our routines have more MAC lines than ND's (625 against 457 in all).
- 26 of our routines have less than half the statements of ND's. One seen cause: our CLAMU stops at an RBUS after 7
  statements and puts the rest as `INTEGER ARRAY` data, where ND's CLAMU (`IP-P2-SEGADM.NPL` line 459) is 53
  statements of IF / FOR code.
- Name agreement is 13%: our texts mostly have made-up names (`S1142`, `D0360`) where ND's source has its own.

The routine-by-routine rows are written by `--rows` and `--json`; they are not copied here.

## Not measured

- How much of each difference comes from the source being a version L with other options than L07.
- Statements over a line end under `@ICR` count as two statements in the wash; how often ND's source does that.
- Routines of ND's source that are in the L07 resident image but that our text does not name (they are not in the
  table at all). The tool only lists routines whose name stands as a label in our text.
- The K05 and M06 texts.
