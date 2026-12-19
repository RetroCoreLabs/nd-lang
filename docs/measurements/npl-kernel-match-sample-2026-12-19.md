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

## Library marks (second run)

What a mark condition means, from ND-60.096.01 section 3.2.3.10 (MAC manual): a symbol is TRUE when
it is in the undefined symbol table (referred, not defined); space is AND, `+` is OR, a leading `-`
is NOT; left to right, no brackets; a true condition assembles the text up to the next `"`.

Measured on the real MAC (ND-100 oracle, `tools/oracle/run-probes-npl.sh` with `ORACLE_MAC=2`), a
probe that refers P1 and P2 and leaves P3, P4 unreferred, one data word per condition, read from the
BRF the real MAC wrote:

| Condition | Real MAC assembled it | Our mac before |
|---|---|---|
| `"P1+P3` | yes | no |
| `"P3+P1` | yes | no |
| `"P3+P4` | no | no |
| `"P3+P1 P2` | yes | no |
| `"P1+P2 P3` | no | no |
| `"P3+P1 -P2` | no | no |
| `"-P3+P4` | yes | yes |
| `"P1 P3+P2` | yes (left to right: (P1 AND P3) OR P2) | no |

The real MAC printed an I/O error (`NO SUCH PAGE`) after the last line of the probe; the BRF it had
written holds the six words above. Our `mac` did not know `+`: it read `P1+P3` as one name. Fixed in
`src/mac/src/mac_stmt.c` (`eval_mark`), with the eight rows as a unit case in
`src/mac/tests/test_mac.c` (seen failing first). The kernel units use `+`, for example
`"8MT1+8MT2+8MT3+8MT4 8DTMT` in U03.

The marks of each version: NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT`. Lines
`LOC/^NAME` (some with a `%value` comment), a blank first line, `@` last; M06 starts with
`PNnnn=0` lines, which are definitions and not marks. LOC is 175777 for most lines and 176000 or
176001 for the rest, as 0.SIN-GEN.NPL refers marks with lines like `175777/8SCSI; 8SCOD` (the
second name lands at 176000). Every `^NAME` is read as one mark: 666 names (K05), 691 (L07),
908 (M06). NOT CHECKED: what the `^` itself stands for, and that the file is the complete final
list of the build. `kernel-match.py --marks FILE` sets every one with `mac -m` for every unit.

Second run (2026-12-19, our `mac` with `+`, each version with its own marks file). The first run
was repeated first with only the `mac` fix and no marks: the counts were the same as the first run.

| | K05 first run | K05 marks | L07 first run | L07 marks | M06 first run | M06 marks |
|---|---|---|---|---|---|---|
| routines in the browser list | 1077 | 1077 | 1017 | 1017 | 1039 | 1039 |
| linked to source (all words equal) | 3 | 2 | 1 | 2 | 1 | 2 |
| a source label exists, words not equal | 300 | 299 | 290 | 288 | 301 | 299 |
| no source label with the routine's names | 772 | 774 | 724 | 725 | 735 | 736 |
| image not loaded | 2 | 2 | 2 | 2 | 2 | 2 |

Reasons when a label exists (one routine can have several candidate labels; counted per candidate):

| Reason | K05 first | K05 marks | L07 first | L07 marks | M06 first | M06 marks |
|---|---|---|---|---|---|---|
| the label's block emits no words | 317 | 96 | 247 | 75 | 308 | 87 |
| a word differs | 116 | 317 | 107 | 277 | 124 | 330 |

What happened to the routines (counted per routine, first run -> marks):

| | K05 | L07 | M06 |
|---|---|---|---|
| no words -> now emits words, a word differs | 189 | 169 | 180 |
| no words -> linked | 0 | 2 (MSAMP, XENDX) | 2 (MSAMP, XENDX) |
| no words -> label now inside a false region | 2 | 1 | 1 |
| words differ -> label now inside a false region | 21 | 21 | 23 |
| linked -> label now inside a false region | 1 (PANEL) | 1 (PANEL) | 1 (PANEL) |

New links: MSAMP (L07 126022, M06 126623, segment 026-S3IMPIT) from MP-P2-PERF-SAMP.NPL (L) lines
191-205, 31 words, 11 of them address words allowed by rule 3; XENDX is a second entry into the same
block (lines 204-205, 6 words, 3 address words).

PANEL is lost: in the version J unit (08-CDR1.NPL, unit J08) it sits between `"-8PACL` and `"`,
and all three versions' lists hold 8PACL, so with the marks the block is not assembled. The image
has PANEL with the same 6 words. The J units are version J source, not the source of K05, L07 or
M06, so a later version's marks need not fit them; why the block is there in the images is not
analysed. The link rule was not loosened for it.

## Result - first run (no library marks)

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
  (`"BADAD` ... `"-BADAD`), and with no marks set our `mac` skips it. The second run (above) sets
  the marks.
- **A plain word differs.** The units are compiled alone with every outside name declared as
  `INTEGER`: the real build's declarations (pass 1) are missing, and the jump form depends on
  labels from earlier units (`npl-decompile-feasibility-2026-12-12.md` section 2). Example:
  M8OUT (J09) differs in one word, 153606 ours, 153616 image (K05/L07/M06); not analysed.

## Third run: the stand-in names from the symbol list (2026-12-20)

Two findings first:

- **Mark names had stand-ins.** add-prelude.py also declares names it finds in `"..."` text, so
  library marks got a stand-in (`INTEGER 8SCSI` in U01). Our npl writes a stand-in as the MAC
  line `8SCSI=*;0`, which DEFINES the symbol, and a defined symbol is never a mark (3.2.3.10).
  From this run on, the tool leaves a mark's stand-in out (an empty line, so the line map does
  not move). With that alone (mode `integer` below) the routine counts are the same as the second
  run; the candidate reasons move (no words 96 -> 64 in K05, 75 -> 47 L07, 87 -> 54 M06).
- **The symbol list:** NDInsight `SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT`, lines `NAME=octal`, the
  name right-aligned in 5 columns (` TODF=000142`), plus comma names (`  ,ST=000007`) that are
  left out. Names with more than one value in the list are left out: 5420 names keep one value
  (K05), 7004 (L07), 7174 (M06). The list does not say what kind a name is.

Three ways to treat a stand-in that the list has (`--prelude`, `--symbols`):

- `integer`: it stays `INTEGER NAME` (as before);
- `symbol`: the unit line becomes `SYMBOL NAME=octal`; our npl then writes `NAME=octal` to MAC,
  the same way the unit's own SYMBOL and DISP names come out, and compiles each use as a constant;
- `value`: the NPL text stays `INTEGER NAME`, and in the MAC text the stand-in's word
  `NAME=*;0` becomes `NAME=octal`: same code for each use, the list's value in it.

Which kind each name had in the real build is NOT known, so neither form is proved right for every
name. What protects the result is the link rule: a routine links only when every word equals the
image, so a wrong kind gives a differing word and no link. It never gives a link that is not there.

| | K05 integer | K05 symbol | K05 value | L07 integer | L07 symbol | L07 value | M06 integer | M06 symbol | M06 value |
|---|---|---|---|---|---|---|---|---|---|
| linked | 2 | 4 | 2 | 2 | 10 | 2 | 2 | 10 | 2 |
| label found, words not equal | 299 | 296 | 299 | 288 | 279 | 288 | 299 | 290 | 299 |
| no label | 774 | 775 | 774 | 725 | 726 | 725 | 736 | 737 | 736 |
| image not loaded | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 |
| npl diagnostic lines, all 70 units | 12711 | 12000 | 12711 | 12712 | 11804 | 12712 | 12713 | 11801 | 12713 |

No unit compiles with no diagnostics in any mode. `value` changes no count: the MAC lines were
rewritten (checked in J09: `MCLRG=34`), but no compared word changed.

New links in mode `symbol` (words compared, of them address words allowed by rule 3):

| Routine | K05 | L07 | M06 | Source (version L) | Lines | Words |
|---|---|---|---|---|---|---|
| CNVER | 103567 | 117173 | 117724 | RP-P2-TAD.NPL | 536-537 | 4, 0 |
| LOWAC / NNJ03 | 023553 | 022763 | 024421 | CC-P2-N500.NPL | 321-326 | 10, 1 |
| R1USR | - | 134430 | 135450 | RP-P2-MSYSU.NPL | 641-661 | 21, 0 |
| W1USR | - | 134444 | 135464 | RP-P2-MSYSU.NPL | 655-661 | 9, 0 |
| MSINI | - | 022535 | 024173 | CC-P2-N500.NPL | 198-204 | 14, 2 |
| 5PRAC | - | 022541 | 024177 | CC-P2-N500.NPL | 200-204 | 10, 2 |
| 5GBUF | - | 022545 | 024203 | CC-P2-N500.NPL | 202-204 | 6, 2 |
| 5CONO | - | 022547 | 024205 | CC-P2-N500.NPL | 203-204 | 4, 2 |

MSINI, 5PRAC, 5GBUF and 5CONO are four entries into one block; W1USR is a second entry into
R1USR's block. MONTH/MNTH1 (K05) and MSAMP/XENDX (L07, M06) stay linked.

The same prelude for other tools: the tool writes the unit text it compiles into its work folder
(`<work>/<L|J>/<unit>/<unit>.npl`); the units in the shared folder are not changed. Another tool
can make the same text with `rewrite_prelude(lines, "symbol", parse_symbol_list(...),
set(parse_marks(...)))` from `tools/npl/kernel-match.py`.

## Files

The files hold the third run (mode `symbol`, with marks); earlier runs' files are in git history.
`prelude` in each file names the mode and list, `units_compiled` the diagnostic count.

- `npl-kernel-match-2026-12-19/sample-K05.json`, `sample-L07.json`, `sample-M06.json`: 10 routines
  per version (the linked ones, then some with a label whose words differ, then some with no label).
- `npl-kernel-match-2026-12-19/match-K05.json`, `match-L07.json`, `match-M06.json`: every routine
  (237, 204 and 225 KB); `library_marks` names the marks file and the number of marks set.

Made with:

    python3 -I tools/npl/kernel-match.py --npl <build>/npl --mac <build>/src/mac/mac \
      --kb sintran-<v>.json --carve <NDInsight>/tools/sintran-segment-carver/versions/<V>-VSX-500 \
      --units L:<units>:<NDInsight>/SINTRAN/NPL-SOURCE/NPL \
      --units J:<junits>:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL-CLEAN \
      --work <scratch> -o match-<v>.json --sample 10 sample-<v>.json \
      --marks <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT \
      --symbols <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT --prelude symbol

## Open

- Whether the version J units should get a version's marks at all (PANEL, above).
- The words that still differ (about 280-300 per version): the kind of each outside name (variable,
  displacement, constant) is not in the symbol list; a mix per name is not tried.
- The missing pass-1 declarations and compiling the units in build order: without them most words
  differ.
- 724-772 routines per version have no source label: most are in parts with no NPL source
  (file system, command processor and the rest in NDInsight `NPL-COVERAGE-AND-GAPS.md`); NOT
  counted per part.
