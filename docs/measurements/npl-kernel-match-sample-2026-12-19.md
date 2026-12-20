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

## Fourth run: each stand-in declared as the kind its uses need (2026-12-20)

Mode `--prelude uses`. For each stand-in name the tool reads how the unit uses it, from the tokens of
our npl's own lexer (`npl --tokens`), and declares it in the one form that accepts those uses, with
the version's value from SYMBOL-1-LIST. The rules, each in `tools/npl/kernel-match.py`
(`name_uses`, `choose_kind`, `uses_prelude`) with its source:

| Use in the unit | Form written on the stand-in's line | Source |
|---|---|---|
| after a period (`X.TYPRING`, `B.NAME`, `VAR.NAME`) | `DISP v; INTEGER NAME; PSID` (NAME=v) | npl.c chain after a period: only a DISP variable, any other name ERROR IN EXPR (measured K01, K11-K14, Y59); ND-60.047.03 3.1.2.2 |
| the same name also read or stored plainly | still the DISP variable (LDA NAME,B / STA NAME,B) | ND-60.047.03 3.1.2 and the Disp example (`M1 * M2 =: RES` is `LDA M1,B ... STA RES,B`) |
| operand of BIT, NBIT, SHZ, SH, SHR, SHL, BONE, BZERO, STEP | `SYMBOL NAME=v` | stmt.inc bit test and FOR STEP, expr.inc shift/bit words: the operand must be a constant (measured U20, U37) |
| after CALL only | no declaration (empty line) | stmt.inc do_go_call: CALL of a name not seen is an entry, JPL I (NAME (measured T07); CALL of an INTEGER is ILL. OPERATION (U02 CALL 9FLER) |
| after GO (or GO FAR) only | no declaration | do_go_call: a name not seen becomes a label, JMP NAME |
| loaded or stored by AD / TAD (`AD:=NAME`, `AD=:X.NAME`) | DOUBLE / REAL instead of INTEGER (also inside the DISP) | npl.h npl_reg_words: AD needs 2 words, TAD 3 (our REAL is 3 words); AD:=INTEGER is ILL. OPERATION (U06 CADRG) |
| inside a `"..."` quote | needs no kind | npl.c quote expression: a name not seen is an address MAC resolves (measured U05) |

The uses do NOT decide two cases, and the page says what was written for them:

- **stored (with or without reads), no field, no constant use**: a global variable and a DISP variable
  both compile. Written: `INTEGER NAME` with its MAC word `NAME=*;0` changed to `NAME=v` (the
  run-3 `value` form). NOT proved.
- **read only**, and names with no use outside quotes: a constant, a global and a DISP variable all
  compile. Written: `SYMBOL NAME=v` (the run-3 form). A read-only name loaded by AD/TAD gets the
  global DOUBLE/REAL form instead (a SYMBOL is one value). NOT proved.

Both choices were measured against the other one (`--open-as disp`: every undecided name a DISP
variable). Linked with `--open-as disp`: K05 7, L07 8, M06 8, against 10, 20, 21 below, so the run
keeps the forms above. The link rule is unchanged (label AND every word equal), so a wrong form can
only fail to link.

A name with no value in the list keeps `INTEGER NAME` (no value is made up); the reason is in the
prelude file. Library marks keep their empty line (third run).

Kinds given, counted per unit and name (L07; K05 and M06 differ only in read/unused/mark, because
the lists and marks differ): read only 4155, unused 2083, DISP field 1155, stored 1196, SYMBOL
(constant use) 612, no declaration (call/go) 927, mark 542, conflict 13.

**Conflicts (13, the same in all three versions): a name both called or jumped to and read.** The
tool keeps the run-3 form for them and lists them in `prelude_conflicts` of each match file:
CHDL1, CHDL2, CXRBG, CXRBP (J13), ERRFA (J14, U26, U31), M1MEX (U02), SLOCK (U02), RET (U21), RETST
(U33), STUPR (U20), WT11 (U43). CHDL1, CHDL2 and SLOCK have no value in the list. No name was found
used both as a field and as a constant.

Results (before = the third run, mode `symbol`, run again with the same build for the new columns):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 4 | 10 | 10 | 20 | 10 | 21 |
| label found, words not equal | 296 | 291 | 279 | 270 | 290 | 280 |
| no label | 775 | 774 | 726 | 725 | 737 | 736 |
| image not loaded | 2 | 2 | 2 | 2 | 2 | 2 |
| units with no error (of 70) | 2 | 3 | 2 | 4 | 2 | 4 |
| npl diagnostic lines, all 70 units | 12000 | 6955 | 11804 | 5759 | 11801 | 5763 |
| errors (from `--messages=json`) | 11810 | 6765 | 11614 | 5569 | 11611 | 5573 |
| routines with no error in their own lines (of 1011) | 409 | 664 | 408 | 749 | 408 | 748 |

- "units with no diagnostics" in the earlier runs counted units with an empty console text; that is
  never empty (the console always ends with `END OF COMPILATION` and the error count), so it was 0
  in every run. The row above counts units whose compile has zero error records.
- Routines here are the `SUBR ... RBUS` bodies found in the unit text (line starting SUBR to the
  next line starting RBUS): 1011. The reverse-NPL page counts 734 routines from the compiler's
  symbol records; the two counts are not the same thing and are not compared.
- No routine linked in the third run is lost.

New links (words compared, of them address words allowed by rule 3; all source version L):

| Routine | K05 | L07 | M06 | Source | Lines | Words |
|---|---|---|---|---|---|---|
| CRHEE | 102770 | 116374 | 117125 | RP-P2-TAD.NPL | 263-272 | 35, 2 |
| CRHEO | 103036 | 116442 | 117173 | RP-P2-TAD.NPL | 293-303 | 39, 1 |
| SNDRE | 106057 | 121640 | 122356 | RP-P2-TAD.NPL | 1161-1201 | 109, 5 |
| MOVIT (K05 also MODE) | 102407 | 116001 | 116532 | RP-P2-TAD.NPL | 64-69 | 21, 1 |
| ZDALT | 022162 | 021575 | 023255 | CC-P2-COMMON.NPL | 860-866 | 16, 0 |
| VSXGE | 006101 | - | - | XC-P2-1.NPL | 10-17 | 22, 0 |
| SNDRF | - | 121511 | 122227 | RP-P2-TAD.NPL | 1115-1147 | 86, 6 |
| ACT5C/CREME (M06 BTRAC/CREME/DTRAC) | - | 116234 | 116765 | RP-P2-TAD.NPL | 198-207 | 34, 2 |
| DMSWQ | - | 151057 | 153374 | MP-P2-DIMIR.NPL | 421-427 | 16, 0 |
| 5XACT | - | 132426 | 133236 | MP-P2-N500.NPL | 44-47 | 10, 1 |
| IACT5 | - | 022514 | 024152 | CC-P2-N500.NPL | 188-204 | 31, 2 |
| ACTRD/NNJ01 | - | - | 024154 | CC-P2-N500.NPL | 191-204 | 29, 2 |

What still stops most units (L07, error records by text, NOT analysed): ILL. STATEMENT 2375 (first
one: U01 line 496 `STGPA=*`), ERROR IN DATA EXPR 346 (first: U01 line 560, a line holding `"`),
ILL. ELSE/FI/OD 340, ERROR IN ELEMENT 208 (first: J01 line 573 `)MCDEF DFFLD $NUM`), DOUBLE DEF
-SGMAD- 66 and -SGLEN- 65 (J04 lines 735-736, MAC-style lines that define and kill these names).

### The prelude for other tools

`npl-kernel-match-2026-12-19/prelude-<v>.json` (K05, L07, M06; about 370 KB each), one JSON object:

    {"version": ..., "generator": "tools/npl/kernel-match.py --prelude uses", "format": ...,
     "units": {"U01": {"lines": [...], "kinds": {"NAME": "disp", ...}}, ...}}

`lines` replaces the unit's first `len(lines)` lines (its stand-in lines), one for one; an empty
string is an empty line, so the line numbers of the unit do not move. `kinds` gives each stand-in's
kind: disp, symbol, none, store, read, unused, mark, conflict. One more step is needed to get the
same MAC text as the matcher: for a `store` name (and a wide read) with a value, the MAC line
`NAME=*;0` (or `;0;0`, `;0;0;0`) becomes `NAME=octal` (`rewrite_mac`); the NPL text alone does not
carry that value.

## Fifth run: the routines that still did not compile (2026-12-20)

The units round trip (ctest `npl_rev_units`, L07 prelude for the U and the J units) had 259 of 735 routines with a
compile error in their own lines. The first error of each was read on its unit line, and every form was compiled
alone on the real NPL-1896D (`tools/oracle/npl-oracle.sh --batch`, own work folder) before it was called ours.
What was found, and whose it is:

| Cause | Whose | What was done |
|---|---|---|
| a name only on the right of a declaration (`INTEGER MSEGM=D0`, `DISP SYWA=SYUWA`, `INTEGER POINTER IW:=WNDN5*2+174000`) had no declaration at all: `add-prelude.py` counts every name on a declaration line as declared | prelude | the matcher adds it (`missing_names`); the form it needs was measured: right of a typed `=` a DISP variable (a SYMBOL there is ERROR IN DECL on NPL-1896D; a global INTEGER is ERROR IN DECL inside DISP ... PSID), right of SYMBOL / DISP-header `=` or of `:=` a SYMBOL (a DISP variable there is ILL. DISP) |
| the same for names used in statements that `add-prelude.py` missed (J14 `IF X=FIXCRT`) | prelude | `missing_names` takes every name used other than after GO / CALL |
| the added declarations made the first line longer than 127 characters (TOO LONG INPUT LINE, U13, U37, J07) | prelude | spread over the stand-in lines, at most 120 characters each |
| a stand-in used with an index (`XSEMS(7)`, `LUADD(X)`) was a SYMBOL or INTEGER: ILL. STATEMENT on NPL-1896D for both | prelude | kind `array`: `INTEGER ARRAY NAME` (NPL-1896D: `NAME=*;0`, the element `LDA ,X I (NAME`), its MAC word gets the list value |
| `MIN NAME` with NAME a SYMBOL (ILL. OPERATION on NPL-1896D; an INTEGER compiles) | prelude | MIN counts as a store |
| widths: the head of a chain loaded by AD (`AD:=RTREF.ACTSEG`) was made DOUBLE, a chained store (`AD:=MEMAD=:CMADR`) was not | prelude | only the last name of a chain takes the register's width; the width goes along `:=` / `=:` chains (`wide_register`) |
| a stand-in the unit declares itself under `@ICR`, over a line end (`SYMBOL RSC=2,` then `LBA=3,`; U08, U34, U35) got a second declaration | prelude | `decl_context` follows `@ICR` up to `@CR`; such a stand-in becomes an empty line (kind `declared`) |
| the line numbers of `npl --tokens` and of the message records were one too high after a line of 128 or more characters (the compiler counts the rest of such a line as a line of its own, U02 line 1687, U21 line 1179), so the uses of every name after it were read from the wrong line | ours (tool output, not the compile) | the records and tokens keep the file's line (`extra_lines` in the lexer); the console text keeps the compiler's numbers; unit test in `tests/npl/test_npl.c` |
| a DOUBLE, TRIPLE, REAL or POINTER variable at the head of a chain (`AD:=RT.ACT`), or a DOUBLE field with a period after it (`B.RT.ACT`): ours compiled it, NPL-1896D says ILL. OPERATION -RT- | ours | fixed; probes KB01..KB11 (an INTEGER head compiles, KB10) |
| a minus before a SYMBOL (`A SHZ -FIVE`, `A:=-7CUTY`): ours said ILL. OPERATION, NPL-1896D folds it to the negated constant (`SHA ZIN SHR 3`, `SAA 177775`) | ours | fixed; probes KB12..KB15 |
| a whole array as a CALL argument (`CALL 9FLER(TRPELIST,4)`): ours said ILL. ELEM, NPL-1896D writes the name | ours | fixed; probes KB16..KB18 |

The probes KB01..KB18 are in `tests/npl/probes` with the real compiler's MAC and console text (made with
`tools/oracle/run-probes-npl.sh`); each failed on our compiler first. NPL probes equal to the real compiler: 1475
before, 1493 now, 0 open.

Routines not compiled, after each step (round trip, L07 prelude):

| Step | Not compiled |
|---|---|
| fourth run | 259 |
| names right of a declaration | 209 |
| and the 120-character lines | 183 |
| and the file's line numbers in records and tokens | 159 |
| and MIN, the width walk, the chain head (prelude) | 124 |
| and `@ICR`, minus before a SYMBOL | 123 |
| and every undeclared name used in a statement | 122 |
| and a whole array as an argument | 122 |

The 122 that are left, by the cause of the first error:

| Cause | Routines | Whose | Example lines |
|---|---|---|---|
| a store into a quote, or a quote after a period (`A:=L=:"TRLREG"`, `A:=L+1=:X."LRSA"`, `"BDTOU"=:"TMSUB"`) | 71 | unit text: NPL-1896D says ILL. OPERATION / ERROR IN EXPR. for every form, the name declared or not (probes PD1..PD9, R1..R5, R9, R10; the older real logs too, U14 `CMTRA+0 ... -TRLRE-`) | U06 200 `MTRWOPER: A:=L=:"MTLRG"`; J06 597 `BBREC: A:=L+1=:X."LRSA"` |
| a quote that goes over two lines (the next line starts with `"`) | 13 | unit text: NPL-1896D ERROR IN DATA EXPR (probe PG1) | J25 177 `"        CALL S3NOALPIT`; U38 137 `*"8DIMI` |
| a minus inside a quote read as an operand (`T+"RDCR-WDCR"`) | 3 | unit text: ILL. OPERATION -WDCR- on NPL-1896D (probe Q1) | U19 276 |
| the unit declares a name twice, or uses one another SUBR declared | 8 | unit text: the older real logs give the same message (J09 `ERROR IN DECL -MRTRE-`, J08 `-LREG-`, J14 `ILL. ELEM -FIXCR-`, J24 `ERROR IN EXPR. -ACTSE-`); U20 `INTEGER POINTER O INCREMENT  -` is DOUBLE DEF on both (probe Q8) | J09 306 `DISP 12;INTEGER MRTREF;PSID`; J14 204 `SEGADM: IF X=FIXCRT GO XCSEGS` |
| a name the version's symbol list has no value for (TSTADD, SEGM, 5COM, 5RWRAP, XFUSG, NBPROGS, RBSIR) | 12 | unit text alone: needs the pass-1 files | J06 273 `FELLX: X.TSTADD; GO FELLS`; J24 1038 `IF A BIT 5COM ...` |
| a name used in two ways no one declaration allows (DRIVER, TSEGA) | 3 | prelude, not decided by the uses | U09 664 `INTEGER SCLES=DRIVER` |
| a store from a wide field or register into a one-word name (`X.ABPA2=:CHADD` with ABPA2 a DOUBLE field, `AD SH 12=:5TDADDRESS`) | 5 | prelude: the width of a store from a DOUBLE field is not read from the uses | U09 456; U23 1349 |
| not decided: the form compiles alone on both compilers, the whole unit takes longer than 240 s on NPL-1896D and was not measured | 7 | open | U38 190 `DISP SYWA=SYUWA`; J17 692 `B8IINDV:` |

Results (before = the fourth run as published; "before, again" = the matcher as committed, run again now with
the kernel browser files of today, which have more routines; L07 with the committed npl too, K05 and M06 with the new
npl, so those two columns are not a pure before):

| | K05 published | K05 again | K05 now | L07 published | L07 again | L07 now | M06 published | M06 again | M06 now |
|---|---|---|---|---|---|---|---|---|---|
| routines in the kernel browser | 1077 | 1915 | 1915 | 1017 | 1824 | 1824 | 1039 | 1896 | 1896 |
| linked | 10 | 12 | 13 | 20 | 24 | 25 | 21 | 24 | 25 |
| npl error records, all 70 units | 6765 | 6802 | 5568 | 5569 | 5569 | 4347 | 5573 | 5613 | 4351 |
| units with no error (of 70) | 3 | 3 | 10 | 4 | 4 | 17 | 4 | 4 | 17 |
| routines with no error in their own lines (of 1011) | 664 | 675 | 763 | 749 | 749 | 890 | 748 | 766 | 889 |

Units round trip (L07 prelude): not compiled 259 -> 122; with some `*` lines 118 -> 142; all NPL 20 -> 20; refused
338 -> 451 (routines that now compile and stop on a form reverse NPL has no rule for).

New link in all three versions, no link lost: CXCFR (L07 also YNREM), CC-P2-COMMON.NPL lines 662-670, unit U03, 32
words compared, all equal, no address words; K05 021450, L07 021216, M06 022776.

New kinds in `prelude_kinds`: `array`, `declared`, and `missing <kind>` for the names the matcher adds (L07: array
211, declared 80, missing symbol 219, missing disp 86, missing read 81, missing store 4, missing conflict 8).

## Sixth run: every word of the listing (2026-12-20)

`mac -L` writes at most six words a row (`src/mac/src/mac_stmt.c`, `asm_list_flush`, `AL_WORDS_PER_ROW`). A
line that emits more - a `)FILL` literal pool of seven or more cells, or a long data line - goes on in rows of
its own with a blank source column: only the address of the row's first word and the words. `parse_listing`
read only rows that start with `file:line`, so it skipped those words. Seen in the L07 work folder of this run:
36 of the U units have such rows, 477 rows in all; U03 line 455 is `)FILL` with six words at 000202, and the
next row is `000212  176000` with no source.

What it changed in the matcher: the end of a label's block (`block_range`, the last word its lines emit) and the
words given to each source line. The words compared are read from the two image files, so they were right
before; only the end of the range could be short, when the last words of a block were on such a row.

`parse_listing` now reads those rows too (`continued=True`, given by `compile_unit`): a row of its own, the MAC
line of the row before it, its own address, no symbol. The old reading stays the default, because
`tools/npl/disk-reverse.py` calls `parse_listing` and reads the same rows itself (`listing_rows`); with the new
reading it would get those words twice. Unit test in `tools/npl/test_kernel_match.py`, seen failing first.

Run with the fifth-run settings (same build, same kernel browser files; "before" is the committed matcher run
again now, and its three match, sample and prelude files are equal to the published fifth-run files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| routines in the kernel browser | 1915 | 1915 | 1824 | 1824 | 1896 | 1896 |
| linked | 13 | 13 | 25 | 25 | 25 | 25 |
| a label, but the words differ | 354 | 354 | 321 | 321 | 338 | 338 |
| no label | 1475 | 1475 | 1402 | 1402 | 1460 | 1460 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |

No link gained and no link lost. One link changed in all three versions: SNDRE (RP-P2-TAD.NPL, unit U42; K05
106057, L07 121640, M06 122356) now compares 111 words, not 109; the two words added are the last two cells of
its literal pool, on source line 1201, and both are address words allowed by rule 3b (PUTPO and MOVIT, each with
one value in the symbol list). For routines with a label whose words differ, only the word count in the reason
changed (K05 105, L07 89, M06 98 routines); the first differing word is the same in every one. Sample and
prelude files are unchanged.

## Files

The match files hold the sixth run, the sample and prelude files the fifth (the sixth gives the same ones); both are mode `uses`, with marks;
earlier runs' files are in git history.
`prelude-<v>.json` is new (above). `prelude_kinds` and `prelude_conflicts` in each match file give
the kinds and the conflicts.
`prelude` in each file names the mode and list, `units_compiled` the diagnostic count.

- `npl-kernel-match-2026-12-19/sample-K05.json`, `sample-L07.json`, `sample-M06.json`: 10 routines
  per version (the linked ones, then some with a label whose words differ, then some with no label).
- `npl-kernel-match-2026-12-19/match-K05.json`, `match-L07.json`, `match-M06.json`: every routine
  (about 400 KB each); `library_marks` names the marks file and the number of marks set.

Made with:

    python3 -I tools/npl/kernel-match.py --npl <build>/npl --mac <build>/src/mac/mac \
      --kb sintran-<v>.json --carve <NDInsight>/tools/sintran-segment-carver/versions/<V>-VSX-500 \
      --units L:<units>:<NDInsight>/SINTRAN/NPL-SOURCE/NPL \
      --units J:<junits>:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL-CLEAN \
      --work <scratch> -o match-<v>.json --sample 10 sample-<v>.json \
      --marks <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT \
      --symbols <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT --prelude uses \
      --prelude-out prelude-<v>.json

## Open

- Whether the version J units should get a version's marks at all (PANEL, above).
- The words that still differ (about 270-290 per version). Since the fourth run each name gets the
  kind its uses need; for stored-only and read-only names the uses do not decide the kind, and a
  choice per name (not one rule for all) is not tried.
- The missing pass-1 declarations and compiling the units in build order: without them most words
  differ.
- 724-772 routines per version have no source label: most are in parts with no NPL source
  (file system, command processor and the rest in NDInsight `NPL-COVERAGE-AND-GAPS.md`); NOT
  counted per part.
