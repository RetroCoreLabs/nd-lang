# Which kernel routines come from which NPL source lines - first run, 2026-12-19

First part of an NPL view for the SINTRAN kernel browser: a matcher that links a routine of the
carved K05, L07 and M06 images to real NPL source lines only when our compiler's words prove it.
No reverse generator yet.

## How it is done

Tool: `tools/npl/kernel-match.py` (Python: it only drives our `npl` and `mac` and compares words;
the compiling stays in the C tools). Unit test: `tools/npl/test_kernel_match.py` (ctest
`npl_kernel_match_unit`).

Inputs, per version:

- the routine list and the symbol lists from the sintran-browser file of that version
  (`sintran-browser --ndinsight <NDInsight> --version <v>`): 1077 (K05), 1017 (L07), 1039 (M06) routines;
- the carved images in NDInsight `tools/sintran-segment-carver/versions/<v>-VSX-500`
  (segments at their `load_address`, the resident common code at 0);
- the compilable units: the s3vs-4 units U01..U45 (source version written as `L`; the build of
  that listing is still not identified) and the version J units J01..J25, outside the repository
  (`~/npl-work/units`, `~/npl-work/junits`). Each unit is compiled alone with our `npl`, assembled
  with our `mac` twice (at 0 and at 10000B).

Every unit line was mapped back to its original file line (NDInsight `SINTRAN/NPL-SOURCE/NPL`,
`SINTRAN/NPL-SOURCE-2/NPL-CLEAN`): the walk is line by line and exact, past the stand-in
`INTEGER` lines and the dropped `@DEV`/`@EOF` lines. All 70 units mapped.

The rule (also in the tool's header and in every output file):

1. one of the routine's 5-character names is a label in a unit's source (a label on a stand-in
   prelude line does not count);
2. the words from that label to the end of its `SUBR ... RBUS` block (literal pool included) are
   compared with the image from the routine's start; all must be equal, except
3. a word that is an address in our assembly (it moves by 10000B when the unit moves) may differ
   only when (a) it points inside the compared range and the image word is the same place shifted
   with the routine, or (b) it points at a unit label whose name has exactly one value in the
   version's symbol lists and the image word is that value.

A name or an address alone never counts. Anything else is `kind: none`, with the reason.

## Result

| | K05 | L07 | M06 |
|---|---|---|---|
| routines in the browser list | 1077 | 1017 | 1039 |
| linked to source (all words equal) | 3 | 1 | 1 |
| a source label exists, words not equal | 300 | 290 | 301 |
| no source label with the routine's names | 772 | 724 | 735 |
| image not loaded | 2 | 2 | 2 |

Linked routines:

| Version | Routine | Image | Source | Lines | Words compared |
|---|---|---|---|---|---|
| K05 | MONTH 014062 | resident | XC-P2-2.NPL (L) | 75-85 | 21 |
| K05 | MNTH1 014063 | resident | XC-P2-2.NPL (L) | 76-85 | 20 (same code, second entry) |
| K05 | PANEL 061422 | 025-S3IRPIT | 08-CDR1.NPL (J) | 383-385 | 6 |
| L07 | PANEL 073617 | 025-S3IRPIT | 08-CDR1.NPL (J) | 383-385 | 6 |
| M06 | PANEL 074717 | 025-S3IRPIT | 08-CDR1.NPL (J) | 383-385 | 6 |

PANEL is 6 words long: the proof is real but short.

Why the routines with a source label did not link (routines counted by the first reason in their
text; one routine can have several candidate labels):

| Reason | K05 | L07 | M06 |
|---|---|---|---|
| the label's block emits no words in our assembly | 202 | 189 | 193 |
| a plain word differs | 97 | 101 | 107 |
| an address word does not resolve to the right symbol | 1 | 0 | 1 |

- **No words emitted.** Checked for CNVERR in U42: the code sits inside a MAC library-mark block
  (`"BADAD` ... `"-BADAD`), and with no marks set our `mac` skips it. The real build chose marks
  per configuration; the versions' `LIBRARY-MARKS` symbol files list them, but how to read that
  file (the two groups 175777 and 176000) is NOT CHECKED, so no marks are set yet.
- **A plain word differs.** The units are compiled alone with every outside name declared as
  `INTEGER`: the real build's declarations (pass 1) are missing, and the jump form depends on
  labels from earlier units (`npl-decompile-feasibility-2026-12-12.md` section 2). Example:
  M8OUT (J09) differs in one word, 153606 ours, 153616 image (K05/L07/M06); not analysed.

## Files

- `npl-kernel-match-2026-12-19/sample-K05.json`, `sample-L07.json`, `sample-M06.json`: 10 routines
  per version (the linked ones, then some with a label whose words differ, then some with no label).
- `npl-kernel-match-2026-12-19/match-K05.json`, `match-L07.json`, `match-M06.json`: every routine
  (246, 206 and 230 KB).

Made with:

    python3 -I tools/npl/kernel-match.py --npl <build>/npl --mac <build>/src/mac/mac \
      --kb sintran-<v>.json --carve <NDInsight>/tools/sintran-segment-carver/versions/<V>-VSX-500 \
      --units L:<units>:<NDInsight>/SINTRAN/NPL-SOURCE/NPL \
      --units J:<junits>:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL-CLEAN \
      --work <scratch> -o match-<v>.json --sample 10 sample-<v>.json

## Open

- Library marks per version: what the `LIBRARY-MARKS` files say, then `mac -m` per version.
- The missing pass-1 declarations and compiling the units in build order: without them most words
  differ.
- 724-772 routines per version have no source label: most are in parts with no NPL source
  (file system, command processor and the rest in NDInsight `NPL-COVERAGE-AND-GAPS.md`); NOT
  counted per part.
