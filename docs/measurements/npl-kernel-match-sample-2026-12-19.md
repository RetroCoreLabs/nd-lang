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

## Seventh run: why the words differ, and two prelude fixes (2026-12-20)

L07, sixth-run settings: 321 routines have a label but a differing word. For 262 of them the first differing
word was read with its unit line, our MAC line, our word and the image word, each word decoded with our mac's
table (`mac --grammar`, as `disk-reverse.py` decodes). The other 59 have only candidates whose block emits no
words. Counted per routine, by its first differing word:

| What the first differing word shows | Routines | Example: unit line / our MAC line / ours / image | Whose |
|---|---|---|---|
| the image has a B-relative word, ours a constant or a global (the name is a DISP variable in the real build) | 85 | MPASE U37 `T:=D0` / `SAT 20` / 171020 SAT 20 / 050420 LDT 20,B; FIXC5 U37 `IF D0>>13 ...` / `SAA 20` / 170420 SAA 20 / 044420 LDA 20,B; MCALL U41 `X:=ZTREG` / `LDX I (ZTREG` / 055077 LDX I *+77 / 054411 LDX 11,B | prelude (the kind the unit's uses leave open) |
| the image word starts other code than our label's first word | 58 | SRESE U41 `SRESER: A:=L=:"CLR"...` / `COPY SL DA` / 146145 COPY SL DA / 044033 LDA *+33; RDISK U30 `X:=CBLST; ...` / `LDX I (CBLST` / 055157 / 174020 BSET ZRO 20; WDISK U30 the same line / 055157 / 174220 BSET ONE 20 | not analysed |
| only the indirect bit differs: ours a constant from the pool, the image a global variable | 45 | GTRT J07 `CURPROG=:ZAREG` / `LDA (4010` / 044004 LDA *+4 / 045004 LDA I *+4; WSEG U41 `T:=SEGTBANK` / `LDT (4320` / 050051 / 051051 LDT I *+51; EDTRM U37 `IF BACKGROUND><0` / `LDA (4004` / 044067 / 045067 LDA I *+67 | prelude (read-only name made a SYMBOL) |
| the same instruction with another distance to its literal-pool cell (the pool differs further on in the block) | 39 | MSG U37 `CALL GET0` / `JPL I (GET0` / 135042 / 135043 JPL I *+43; MOFIX U41 `CALL GET1` / 135164 / 135167; SLRMO J07 `CALL GET0` / 135000 / 135006 | a later word; not analysed |
| other | 15 | RTON J07 `X.ACTPRI BZERO 5RTOFF` / `LDA ,X ACTPR` / 046017 LDA 17,X / 046001 LDA 1,X; RTOFF J07 the same; SPLRE U41 `"BFIELD".BPIUSINDX=:CBPIDX` / 046157 LDA 157,X / 046357 LDA -21,X | not analysed |
| the label's first word is on a stand-in line | 11 | P2CCC U03 `INTEGER BAK01` / `BAK01=*;0` / 044024 / 045026; 7WHO J12 `INTEGER D1400` / 146173 / 146106; 7CPCO J12 `INTEGER E2200` / 170400 / 171001 | not analysed |
| a field of an instruction is 0 in ours: the name is used only in a `*` MAC line, gets no stand-in, and our mac assembles an undefined name as 0 | 7 | M8OUT J09 `FELLS: *IRR ALEVB DT` / 153606 IRR 6 / 153616 IRR 16 (ALEVB=10 in the list); B8OUT J09 the same; SSSWP U41 `*IRW MLEVB DP` / 153402 / 153422 (MLEVB=20) | prelude |
| an address word that does not resolve (the same undefined names, here next to a label) | 2 | MUDMA U14 `*IRR ALEVB DT`, image 153616; COSPS U14 `*IRW MLEVB DP`, image 153422 | prelude |

Not found among the first differing words: a word that our npl compiles differently from NPL-1896D. So no npl
change was made.

Fixes, in `tools/npl/kernel-match.py`, both off unless asked for (`--corpus`, `--define-undefined`); unit
tests in `tools/npl/test_kernel_match.py`, each seen failing first:

- **Undefined MAC names get the list value** (`mac_defines`). After the unit is assembled, `mac -u` lists the
  names still undefined; each one with exactly one value in SYMBOL-1-LIST is given that value with `mac -d`
  for both assemblies. In the real build the unit is assembled with the others, so the name has its value at
  the end of the build. Left out: library marks; names in a library-mark condition line (a condition tests
  whether a name is undefined, ND-60.096.01 3.2.3.10); names used in a literal `(NAME`. Why the last: with
  S500S=13552 given, our mac put `(S500S` into the same pool cell as an equal literal. The image keeps two
  cells (5XACT, U20, L07 132426: `LDX *+12` in the image, `*+11` in ours), and how the real MAC pools such a
  literal is not measured. Given per version: K05 635, L07 732, M06 752 names over all units.
- **The kind from the other units** (`corpus_kinds`, `corpus_form`). A name that a unit only reads, stores
  or does not use, which that unit does not declare itself, takes:
  - a **DISP variable** when another unit uses it after a period or right of a typed `=`, and no unit uses it
    as a constant (example: `BREG.ZTREG` in version J 23-WINCHESTER-POF.NPL);
  - a **global variable** when another unit stores it, this unit only reads it, and its list value is outside
    -128..127. A B-relative instruction has an 8-bit signed displacement, so a DISP variable cannot have that
    value.
- **First tried and not kept:** "stored in another unit, so a global", with no value test. It gave 51 L07
  links but lost 8 linked ones (IACT5, ACTRD/NNJ01, RSTAR, MSINI, 5PRAC, 5GBUF, 5CONO, 5XACT). Measured on L07:
  5CPUSTOPPED (value 177763 = -15) is stored in U20 (MP-P2-N500.NPL). There the image has a DISP variable on B:
  XTER500 at 145372 begins `LDA -15,B` (`IF 5CPUSTOPPED><0`), and OKRET has `MIN -15,B` at 145450. In U04
  (CC-P2-N500.NPL line 299) the same `IF 5CPUSTOPPED><0` is `SAA 177763` in the image, a constant. So a store
  alone leaves global or DISP open, and one name can have different kinds in different units. The "one kind per
  name for the whole build" idea behind `corpus_kinds` is therefore NOT proved. Each link still stands only
  on the rule (label and every word equal).

Results (before = the sixth run, the committed matcher run again now: the same match files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 13 | 31 | 25 | 53 | 25 | 54 |
| a label, but the words differ | 354 | 336 | 321 | 293 | 338 | 309 |
| no label | 1475 | 1475 | 1402 | 1402 | 1460 | 1460 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |

No link was lost in any version. npl error records did not change (K05 5568, L07 4347, M06 4351).

New links, by name (start address):

| Step | K05 | L07 | M06 |
|---|---|---|---|
| undefined names + DISP from other units | TECHO 006131, CLRBM 014433, ICHAI 022303, OCHAI 022312, FSEMA 022525, CALLR 022711, ATRNS 054767, OVERL 055022, SSSWP 055105, ZXCHK 062246, PUTPO 102330, IEDCH/SPPR9 103537 | ICHAI 021716, OCHAI 021725, FSEMA 022157, CALLR 022343, P2RPI/CLRBM 066341, OVERL 070571, SSSWP 070654, LIBAT/ZXCHK 104016, PUTPO 115720, GETPO 115740, IEDCH 117143 | ICHAI 023376, OCHAI 023405, FSEMA 023615, CALLR 024001, P2RPI/CLRBM 067445, OVERL 071670, SSSWP 071753, ZXCHK 104774, EUSEL/PUTPO 116451, GETPO 116471, D1225/IEDCH 117674 |
| and globals stored elsewhere, value outside -128..127 | OKMON 023615, MONIC 023620, MCCO 023634, SPITM 024111, RN5ST 024453, WN5ST 024461 | ESC5O 022203, OKMON 023025, MONIC 023030, MCCO 023044, SPITM 023320, GCPUD 023624, GETC5 023647, RN5ST 023662, WN5ST 023670, CMSTY/CRTRG 120462, CMESC 120640, CMSDA 120746, NOWTS 121422, 5RRTW 132352, DECOM 135361, DECOE 135440, CHACT 146464 | ESC5O 023641, EMONI 024457, OKMON 024463, MONIC 024466, MCCO 024502, SPITM 024756, GETC5 025361, RN5ST 025413, WN5ST 025421, PRITI/NACCO 054201, CMSTY 121200, CMESC 121356, CMSDA 121464, NOWTS 122140, 5RRTW 133162, DECOM 136252, DECOE 136331, CHACT 150531 |

L07 links of the rejected broad rule that the value test does not give: PNW5S 023364, INW5S 023370, 5RESW
026156, 5RELW 026211, BUSCD 054641, MODIN 101322, MODI1 101323. Their names were not looked at one by one.

L07 after the fixes, first differing words counted the same way (234 with a word reason): image B-relative 67,
other pool distance 56, other code at the image start 53, other 30, indirect bit 9, address word not resolved 9,
label on a stand-in line 9, field value 1.

## Eighth run: GO to another unit, quoted pointers, MIN "P" (2026-12-20)

Method. L07, seventh-run settings. For each of the 222 routines whose label's words differ, our block was lined up
with the image words by a longest-common-run match. The 8-bit displacement of every P-relative word was masked, so
that a pool moved by one cell does not count. The first place that does not line up was read with our MAC line.
Counted per routine below, by the seventh-run group of its first differing word:

- a = word 0 is other code;
- b = the same P-relative instruction with another displacement;
- other = every other first differing word.

The sorting into rows was done by a script on the decoded words. About 30 routines were also read by hand (the
examples). The rows "words inserted" and "other" are not resolved.

| What the first place that does not line up shows | a | b | other | Examples |
|---|---|---|---|---|
| the image has a DISP variable (B-relative), ours a constant, a literal or a global | 8 | 8 | 52 | RFWAQ U10 `LDX I (SCWAQ` / image `LDX -57,B`; HDSIN U19 `STT I (CMODI` / `STT 104,B`; RECSE U19 `SAA 77` / `LDA 77,B` |
| words inserted, or other words at a pool (`)FILL`) or after the code | 5 | 22 | 10 | BBREC U42: the image has `STA 21,X` after `COPY SL DA` (cause below); STSLI J24: the image starts with `BSET ONE 0`; MOFIX U41: 9 words more in the image at `LDASG SGSTA` |
| the image words there are other code (under 1/5 of our words line up): the routine at that address is not the block of our label | 31 | 0 | 1 | RDISK/WDISK U30 (image `BSET ZRO 20; JMP *+2`); MSG/SWPLO in 071-S3SM (MSG of U37 links at 102453); GET0..GET6 J12 (version J source) |
| GO to a name outside the unit: ours `JMP *+0`, the image `JMP I *+n` through a pool cell, so every later pool distance is one more | 0 | 8 | 15 | MSG U37 `GO RET`; MPASE U37 `GO RET`; BB8OU U42 `IF ... GO MOURE` (`JAZ` in ours, `SKP DA UEQ; JMP I` in the image) |
| the image words are zero, or our block is not at that address | 11 | 1 | 0 | MNTH1, ERR22 and TECHO (resident, image words 000000); SET10 U44 |
| a `CNVBYADR`/`CNVWADR` address line: one word 0 in ours, `SAD 5; ADD I; SAD ZIN SHR 6` in the image | 0 | 7 | 0 | XN500, XRSTA, IFM50 |
| the indirect bit: ours a constant from the pool, the image a global | 1 | 0 | 6 | MBSUS U20 `LDA (4137` / `LDA I`; FIXC5 U37 `LDA (4227`; EDTRM U37 `LDA (4214` |
| a name used only in a `*` MAC line is 0 in ours (`LDATX 0`, `IRR` field) | 0 | 2 | 4 | SHIST U14 `IRR ALEVB DP`; M88IW J17 `IRR ALEVB DA`; ZBGET U37 `LDATX 0` |
| other, not resolved | 10 | 8 | 10 | MRSEG J11, FIXC U37, MCALL U41 |

So group (b) is mostly not a pooling question: the extra pool cell in the image belongs to an instruction further
on in the block (the `GO` rows, the quoted pointers, the address lines). No case was found where the real MAC pools
an equal literal differently from our mac. Nothing in mac was changed.

### Fixes (each test seen failing first)

1. **Quoted names that are stored to are POINTERs** (`quote_stores`, `quoted_pointers` in `tools/npl/kernel-match.py`).
   Measured on NPL-1896D with the new probes `tests/npl/probes/QK01..QK06`:
   - with `DISP 21; INTEGER POINTER LRSA`, `A:=L+1=:X."LRSA"` is `STA ,X LRSA`;
   - `A:=L=:"RSRET"` is `STA ,B RSRET` and `GO RSRET` is `JMP I,B RSRET`;
   - `MIN "RSRET"` is `MIN ,B RSRET`;
   - a quoted DISP INTEGER that is stored to is `ILL. OPERATION` (QK03).

   The units store into `"LRSA"` (U42), `"RSRET"` and `"XXHOM"` (U37). Ours had no declaration for them, so npl
   reported an error and wrote no word. The image has `STA 21,X` (BBREC) and `STA 57,B` (HDLC); the list values
   are LRSA=21, RSRET=57, XXHOM=51. A name stored to through a quote, in this unit or another, that the unit does
   not declare and whose value is in -128..127, is now declared `DISP v; INTEGER POINTER NAME; PSID`. If the
   name's plain uses in the unit are only GO, it replaces the stand-in. A plain read or store of a pointer goes
   through it, so a name with plain reads or stores keeps its old kind. DISP and not global is a choice (a B
   displacement holds -128..127), not measured; each link is proved only by the rule. Tests:
   `test_kernel_match.py`, "quote stores", "quoted pointers", "uses prelude: a quoted pointer".
2. **npl: `MIN "P"` for a DISP pointer and for a global pointer** (`src/npl/compiler/stmt.inc`, `do_min`).
   - Real compiler: `MIN ,B P` (QK02) and `MIN I (GP` (QK06).
   - Ours wrote `MIN P` for both. It now uses the same form as a store to `"P"` (`emit_self`).
   - Q10 (a SUBR's own pointer, `MIN PT`) is unchanged.
   - Test: probes QK02 and QK06 in `npl_unit_tests` failed before the fix; with QK01..QK11 all 1504 probes are equal now.
3. **GO to a name outside the unit** (`subr_entries`, `uses_prelude` argument `entries`).
   Measured with probes `tests/npl/probes/QK07..QK11`:
   - `GO RET` with `SUBR RET; RBUS` declared and no body is `JMP I (RET`;
   - `IF A=0 GO RET` is `SKP DA UEQ; JMP I (RET`;
   - with RET not seen, both are `JMP RET` / `JAZ RET`.

   That is the image's form: MSG U37 `GO RET` is `JMP I *+7` at 102514. RET (list value 10341) is declared by no
   unit of ours. A stand-in whose only uses in the unit are GO, that the unit does not declare, and that is a SUBR
   entry of another unit or has a list value, is now declared `SUBR NAME; RBUS`.
4. **A literal name gets its list value unless another literal has the same value** (`mac_defines`). The
   seventh run kept every name in a `(NAME` literal undefined because of 5XACT: an equal literal, our mac shares
   the cell, the image does not. With fix 3, `JMP I (RET` needs RET's value in its pool cell. A literal name is
   now left undefined only when another literal of the unit (an octal number, a list name, or a NAME=octal of the
   MAC text) has the same value. Only then can sharing a cell change a word. Test: "mac defines", two cases.

Fixes 1, 3 and 4 work only with `--corpus` (and `--define-undefined` for 4), as before.

### Results (before = the seventh run, the committed files)

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 31 | 42 | 53 | 75 | 54 | 73 |
| a label, but the words differ | 336 | 323 | 293 | 272 | 309 | 288 |
| no label | 1475 | 1477 | 1402 | 1401 | 1460 | 1462 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5568 | 5435 | 4347 | 4204 | 4351 | 4208 |

No link was lost in any version. New links, by name (start address):

| | New links |
|---|---|
| K05 | 5RESW 026156, 5RELW 026211, MODIN 055506, 5HIOU/MODI1 055507, GTRT 056266, MPASE 070070, MPAGE 070072, RERRP 070120, GERDV 070232, MMPER 102424, REDOM 103503 |
| L07 | PNW5S 023364, INW5S 023370, 5RESW 026156, 5RELW 026211, SLRMO 027530, BUSCD 054641, SHRSO 070607, WSEG 071537, WSEGX 071607, GTRT 072036, MODIN 101322, MODI1 101323, MPASE 102363, MPAGE 102365, RERRP 102413, GERDV 102525, ETRN1/ZCRAS 103356, PRIMH/REDOM 117107, DOTER 117407, BBREC 117710, BMTMO 120264, MMPER 126000 |
| M06 | 5RESW 026156, 5RELW 026211, BUSCD 055115, SHRSO 071706, WSEG 072636, WSEGX 072706, GTRT 073135, MODIN 102300, MODI1 102301, MPASE 103135, MPAGE 103137, RERRP 103165, GERDV 103275, ZCRAS 104126, REDOM/SX5D 117640, DOTER 120176, BBREC 120441, BMTMO 121002, MMPER 126601 |

L07, step by step: fix 1 alone gave 56 (BBREC, BMTMO, ZCRAS); with fixes 2 to 4 it is 75. "No label" moved by one or
two in each version; why was not looked at.

The largest cause left is the first row of the table: a name the image addresses B-relative that our prelude makes a
constant, a literal or a global. HDLC, Z0PHY and Z0USR (U37) now fail only there (`LDT I (XXSBK` in ours,
`LDT 47,B` in the image).

## Ninth run: MAC instruction names in the stand-in prelude (2026-12-20)

The fault. The stand-in prelude declared names that are MAC instructions or register fields, for example
`INTEGER PON` in J06. The cause is in `tools/npl/add-prelude.py`, `strip_text`: it stops reading at `*` only
when the `*` starts a statement (nothing before it on the line, or a `;` just before it). After a label
(`REDOM: *PON`, `MLVLOC: *IOF`) the MAC text is read as NPL. Every name in it that the unit does not declare
becomes a stand-in. Our npl's lexer (`npl --tokens`, which `kernel-match.py` reads) does see that text as
MAC, so these names have no use at all in the NPL text.

Measured on the ND-100 oracle (`tools/oracle/run-probes-npl.sh`; MAC with `ORACLE_MAC=2`; our npl gives the
same MAC text, byte for byte, for every NPL probe below):

| Source | Real NPL-1896D writes | Real MAC |
|---|---|---|
| `INTEGER IOF`, `S: *IOF` | `,IOF=*;0` and `IOF` | no error; `IOF` is 150401 |
| `S: *IOF` (not declared) | `IOF` | - |
| `INTEGER PON`, `S: *PON` | `PON=*;0` and `PON` | `ILL. MNEMONIC   PON`, 1 diagnostic; `PON` is still 150410 |
| `S: *PON` (not declared) | `PON` | no error; 150410 |
| `INTEGER PON`, `S: *PON`, `A:=PON` | `PON=*;0`, `PON`, `LDA I (PON` | - |
| `S: IOF` / `S: A:=IOF` (not declared, NPL text) | nothing | NPL: `ILL. ELEM -,IOF-` / `ILL. OPERATION -,IOF-` |
| MAC text `PON=*;0` with nothing after it | - | `ILL. MNEMONIC   PON` at the `=` line |
| MAC text `IOF=*;0`, `IOF` | - | `ILL. MNEMONIC   IOF`; `IOF` is 150401 |
| MAC text `QQQ=*;0`, `QQQ` | - | no error |

So the real NPL puts a `,` in front of a declared name only when that name is in its own MAC-word table
(`src/npl/compiler/macwords.inc`): IOF, ION, TRA, JMP, LDA, BSET, WAIT, MST, JPC, JPL, BSKP, STA, COPY, DA, DT,
SA and ONE are in it, and their `*` lines were already the instructions. PON, POF, IRW, IRR, LBYT, MON, RDIV, IOX,
EXR, SRB, SBYT and ZRO are not in it. For those, the real MAC refuses to give a permanent symbol a new value
(ILL. MNEMONIC). Our mac took the new value with no message, so `*PON` became the variable's address (J06 BBREC
`PON` was 000003).

Fixes (each test seen failing first):

1. `tools/npl/kernel-match.py`, `uses_prelude` argument `macwords` (`mac_words`, from `mac --grammar`): a stand-in
   that is one of our mac's permanent symbols and has no use in the NPL text gets no line (an empty line; the
   line map is kept). In the real source these names are not declared. A name that is used in the NPL text
   keeps the kind its uses give. Always on in mode `uses`; `decided` kind `mac word`. 174 stand-ins in each
   version. Tests in `test_kernel_match.py`: "uses prelude: a MAC word with no use in the NPL text ...",
   "with no MAC word list ...", "mac words: ...".
2. Our mac, `src/mac/src/mac_stmt.c` (assignment): `NAME=...` for a permanent symbol is now the error
   `ILL. MNEMONIC NAME`, and the symbol keeps its value. Test `[31]` in `src/mac/tests/test_mac.c`
   (PON=*;0, IOF=*;0, QQQ=*;0). mac_unit and mac_brf pass. With fix 1 in place, the matcher results are the
   same byte for byte with and without this fix. Only IOF and PON were measured. The rule is applied to every
   permanent symbol; the other names were not measured.

Results (same settings as the eighth run; "before" = the eighth-run files, and the committed matcher run again
now gives the same L07 match, sample and prelude files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 42 | 45 | 75 | 77 | 73 | 77 |
| a label, but the words differ | 323 | 321 | 272 | 268 | 288 | 285 |
| no label | 1477 | 1476 | 1401 | 1403 | 1462 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5435 | 5435 | 4204 | 4204 | 4208 | 4208 |

| | Gained (start address) | Lost |
|---|---|---|
| K05 | MUDMA 033777, COSPS 036667, CBRER 102460 | none |
| L07 | MUDMA 053276, SNDBU 116036, CBRER 116064 | SLRMO 027530 |
| M06 | REEDU/MUDMA 053720, COSPS 055234, SNDBU 116567, CBRER 116615 | none |

The first lines of three of the gained routines are such lines: MUDMA `MUDMA: *IRR ALEVB DT;` (U14), COSPS
`COSPS:  *IOF` (U14), SNDBU `SNDBUF:*IOF` (U42). CBRER (U42) has no such first line; which word changed in it
was not looked into.

The lost one, SLRMO (J07, L07). J07 ends in `END OF FILE`: the file ends inside an `@MAC` block or after a false
`@LIB`. Both the real NPL-1896D and ours then leave out the tail of the MAC text. Measured with J07 as compiled
before and after this run, with ours equal to the real compiler byte for byte both times: 245 lines before, 206
lines after. Where the cut falls depends on how long the text is. With 20 fewer stand-in lines, SLRMO, CHDFP and
the end of RTOFF are now after the cut, so SLRMO has no label. Why the real compiler cuts at that place was not
looked into. SLRMO's link had not come from a MAC instruction line. Its one allowed address word was
`LDA (5FDSZ` (value 000004), not a `*` line.

## Tenth run: marks with a blank after ^, and the given values in the prelude file (2026-12-20)

Two corpus faults found by the decompiler work (`npl-decompile-corpus-2026-12-20.md`, round 17), each checked here
first.

**1. Library marks written with a blank after `^`.** `parse_marks` read `^[0-7]+/\^([A-Z0-9]+)` and skipped lines
like `175777/^ 8MT1`. Read from the files' bytes (CRLF lines, no tabs; the only characters are digits, letters,
`/ ^ % = @` and the blank):

| | lines `LOC/^ NAME` | names in them | name length with a blank | name length without | marks read before | now |
|---|---|---|---|---|---|---|
| K05 | 40 | 38 (8MT1, 8MT2 twice) | always 4 | always 5 | 666 | 704 |
| L07 | 42 | 40 (8MT1, 8MT2 twice) | always 4 | always 5 | 691 | 731 |
| M06 | 0 | - | - | 4 or 5, no blank | 908 | 908 |

So in K05 and L07 the name is right-aligned in five columns after `^`, the way the symbol lists right-align
theirs (` 5REP=000016`); the blank is not part of the name. This file is not MAC input, so the real MAC was not
measured for it. The new marks in L07: 8LOG, 8XON, 8BD1-8BD4, 8MD1, 8MD2, 8MT1, 8MT2, 8TR5-8TR9, CAMA, 8LP1, 8LP2,
SLP1-SLP9, 8BU7, 8ACC, 8BP2-8BP9, 8ADP, 8DIR, 8RON. Fix: `MARK_LINE` takes one optional blank after `^`. Test
"marks file: a 4-character name right-aligned after ^ is a mark" (seen failing first).

**2. Instruction names with no value (`*PION`, `*STZTX`, `*LDATX`).** Measured with our mac: an undefined name used
as an instruction with no operand assembles as 000000 with no diagnostic, and `mac -u` reports it as undefined;
with an operand (`LDATX 3`) it is `undefined instruction`. With `-d STZTX=143305 -d PION=150412` the words are
143305 and 150412. The names are in SYMBOL-1 of all three versions (PION 150412, PIOF 150405, LDATX..STDTX
143300..143306), and the matcher run (`--define-undefined`) did give them: J06 got `PION=150412` through `mac -d`.
The cause was elsewhere: `mac -d` values were not in `prelude-<v>.json`. Every compile from that file alone (the
decompiler, `npl_rev_units`) had them undefined, so J06 BDOUT `*PION` was 000000 there. Names used only in MAC
text skipped by a false library condition (U15 after `"8LPPU`) make no words at all, and are not part of this.

Fix, `prelude_with_defines` in `kernel-match.py`: the values `mac_defines` finds are written into the prelude lines
as MAC text `*NAME=octal`, at the end of a line (a `*` takes the rest of the line; more values on the same line are
split by `;`), and the matcher then compiles that prelude with no `-d` for them. Two ways that did not work, each
measured:
- `SYMBOL NAME=octal` declares an NPL name and changes the NPL code where the unit uses the name: U27 `T:=DRIVE` was
  `LDT (DRIVE` with `mac -d`, and `SAT 177777` with `SYMBOL DRIVE`.
- Letting the lines grow: a line of 128 characters or more is read differently by npl, as by the real NPL-1896D
  (`npl.c`, measured earlier). M06 J09 had three `ERROR IN ELEMENT` at column 128. Lines now stay at 127
  characters or fewer. A value that fits on no line stays a `mac -d` option. Such values: K05 25, L07 25, M06 24
  (`mac_given_values_not_in_prelude`), so for those a compile from the prelude file alone still leaves the name
  undefined.

Checked over all 70 units in each version, comparing `mac -d` with the new prelude (mode `uses`, no `--corpus`):
error counts are the same, and the words are the same except in U33, U36, J02, J07, J09 and J12. Each of those six
ends in `END OF FILE`, where the place of the cut depends on the length of the MAC text (ninth run, SLRMO). The
differing words are only the last 1-2 words at the cut (U33 and U36 none, J02, J09 and J12 one, J07 two).
Tests (seen failing first): "prelude defines: ..." (four checks) in `test_kernel_match.py`.

Results (same settings as the ninth run; "before" = the ninth-run files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 45 | 46 | 77 | 78 | 77 | 77 |
| a label, but the words differ | 321 | 320 | 268 | 267 | 285 | 285 |
| no label | 1476 | 1476 | 1403 | 1403 | 1461 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5435 | 5436 | 4204 | 4205 | 4208 | 4208 |
| library marks read | 666 | 704 | 691 | 731 | 908 | 908 |
| values given to undefined names | 981 | 1004 | 1094 | 1121 | 1119 | 1119 |

| | Gained (start address) | Lost |
|---|---|---|
| K05 | NACCO 035625 (U14) | none |
| L07 | NACCO 053547 (U14) | none |
| M06 | none | none |

Which fix did what, measured on L07 by running the new prelude with the old mark pattern: 77 linked and 4204
error records, the same as the ninth run. So NACCO and the one extra error come from the marks. NACCO
(`NACCOUNT`, U14) is in text that U14 makes depend on the `"8ACC` condition; 8ACC is one of the new marks. The extra
error is J01: 8RON is now a mark, so its stand-in is dropped (marks rule, earlier runs), and J01 line 1001 uses 8RON
in NPL text: `ILL. ELEM -8RON-`. The errors on lines 1001-1002 change from two to three. The J09 MC144 and U43 CATES
cases the decompiler named are not linked in this run either. Why was not looked into.

## Eleventh run: "NAME/" back into the unit, the listing quote in the J units (2026-12-20)

A fault the decompiler work found (`npl-decompile-corpus-2026-12-20.md`, round 18, step 0): a MAC line `NAME/` sets
the location counter to NAME's value; when NAME is a stand-in (`98END=*;0`, a word of the unit itself) the code after
it is assembled over words already there. Checked here first.

**What our assembly does (measured with our npl and mac on every unit, L07 prelude of the tenth run).** Location sets
naming a stand-in with no value, and the words written over after them:

| unit | line | stand-in | words written over (L07) |
|---|---|---|---|
| J12 | `98END/` | 98END | 63 |
| J20 | `YENDC/`, `7ENDC/` | YENDC, 7ENDC | 131, 27 |
| J04 | `*+8RT2/` | 8RT2 | 493 |
| J02 | `*+$NOC /`, `*+$NOADR /` | NOC, NOADR | 6, 208 |

The other addresses written twice (J01 `*+40/` and `*+30/`, J21 `*+XID13/`, U01 and U13 `*-1/`, `*0/` and the like)
come from location sets with no stand-in in them; the `*-1/` and `*-1/word` forms rewrite a word on purpose in the real
sources too (U09 `INTEGER SMASK:=0; * *-1/1@5SCIN+^`). They are not part of this fault and were not looked into further.

**Why 98END, YENDC and 7ENDC had no value: they are defined in the unit itself, behind a listing quote.** The version J
listing (NDInsight `SINTRAN/NPL-SOURCE-2/NPL/12-EX-MRES-SINA.NPL`) has

    072733   *"
    "072733   *98END=*
    ...
    172517   *98END/
    072733

The quote stands in front of the address column, so it is not source text: the listing puts it on the line after a MAC
line that holds a quote (`*"-8XMSG`, `*"`, `*"8BACS` ...). `clean-unit.py` drops it for the s3vs-4 units; NPL-CLEAN,
which the J units are made from, kept it (`" *98END=*`). Our npl reads that quote as NPL text and the MAC line
`98END=*` never reaches MAC, so the prelude stand-in `INTEGER 98END` (`98END=*;0`, address 4) was what `98END/` went
to. In the real build 98END=072733, the address after the unit's first part, and the address column after the `/`
line shows the counter going back to exactly that (`072733`). The version J symbol table agrees
(`BOUT-6.SYMB`: `98END:072733`). J20 is the same: `"143242   *)KILL YENDC; YENDC=*` and
`"075600   *)KILL 7ENDC; 7ENDC=*`. There are 348 such lines in the 25 J listings (lines `^"` + six octal digits);
NPL-CLEAN has the same line count as each listing (checked for all 25), so the lines map one for one.
Two lines have two or three quotes in front (`""065352` in 09-CDR2, `"""131435` in 24-SYMBOLIC-DEBUGGER); what that
means was not found out, and those lines are left as they are.

98END has no value in the K05, L07 or M06 symbol lists; only version J's SYMBOL-2-LIST has one (`98END=076416`), and
that list is the final value of a name the J sources `)KILL` and define again (`BOUT-6.SYMB`: `)KILL 98END;98END=7ENDC+`).
So a symbol-list value would have been wrong here: the right value is the unit's own definition.

**The real MAC, measured (ND-100 oracle, `npl-oracle.sh`, fresh output folders; probes in the scratch folder, not kept):**
- `X=*` / `1;2;3` / `X+1/` / `7;6`, and `X=*` / `1;2;3;4` / `X+1/` / `7` / `X+3/` / `5`, and `Y=*;0` / `1;2;3` /
  `Y/` / `4`: 000000 DIAGNOSTICS, and the BRF (`ORACLE_MAC=2`) is byte-equal to our mac's `-B` for all of them: the
  later word replaces the earlier one, and that is all.
- `X=*;0` / `1;2;3` / `X=*` / `4;5` / `X/` / `6`: the real MAC prints `ERROR AT: 000005 **** ALREADY DEFINED     X`
  and 000001 DIAGNOSTICS; the BRF is byte-equal to ours, so X has the NEW value (6 at address 4). The manual says the
  same (ND-60.096.01, ALREADY DEFINED: "The value of the symbol's latest definition is used"). **Our mac gave no
  diagnostic.** Fixed in `src/mac/src/mac_stmt.c` (a second `NAME=` with no `)KILL` between is ALREADY DEFINED, counted,
  and the new value is used); test `[32]` in `src/mac/tests/test_mac.c`, seen failing first (two checks).
- The listing: `)9ASSM NAME:MAC,"NAME:LST",` writes the source lines and the error lines only, no addresses and no
  words. So the real listing cannot say which word a line made; our `mac -L` column of words (the final image) has
  nothing in the real listing to be compared with, and was not changed.

**Fixes in `kernel-match.py`** (tests seen failing first, in `test_kernel_match.py`: "listing quotes: ..." two checks,
"stand-in overwrites: ..." two checks):
- `--listings J:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL`: `listing_quote_lines` finds the lines with the quote in front of
  the address, `strip_listing_quotes` takes the quote off the matching unit lines, and the unit is compiled from that
  copy (in the work folder). The unit file is not changed; the line map is still made from it. `prelude-<v>.json` names
  the changed lines per unit (`listing_quotes_removed`, unit line numbers), so a tool compiling a J unit from that file
  can do the same; the match file has the count per unit.
- `standin_overwrites`: after the assembly, the addresses written again after a location set that names a stand-in
  with no value. A routine whose range holds such an address is refused, by name, with the line and the stand-in
  ("refused, N of its words are written over after MAC line ..."), and `prelude-<v>.json` lists those units under
  `words_overwritten` (MAC line, statement, names, word count, first address); the match file has
  `units_with_words_overwritten`. Units with words written over now, all three versions: **J02** (`*+$NOC /` 6 words,
  `*+$NOADR /` 206-213) and **J04** (`*+8RT2/` 493-495). In both the line is in a `)MCDEF` macro body or a table the J
  listing holds as MAC text (`8RT2=8RTN@4-8RTN`, `BUF=*; )KILL BUF; *+$NOC /`), which our npl reads as NPL; no routine
  the matcher tried lies in those words, so nothing was refused in this run.

**Found, not fixed: J09's `@MAC`.** The listings never show the `@` line that ends an `@MAC` block (09-CDR2 line 64,
13-MRES-SINI line 997, 24-SYMBOLIC-DEBUGGER line 2429), so in the J units such a block runs to the end of the unit.
J13 and J24 were already that way. J09 was not, by accident: its line before `@MAC` is `"065352   ` with the listing
quote, our npl read the quote as an error that throws the next line away (measured earlier, probes QC01..QC09), and
`@MAC` was lost. With the quote taken off, J09 from line 64 on is raw MAC text: 180 lines of NPL go to MAC as they are,
the labels after it are gone (M8OUT, B8OUT, CBGET, MERRC, M8OIN, M88IW now have "no label"), and J09's npl errors
fall from 126 to 1. None of those routines was linked before.

**Results** (same settings as the tenth run plus `--listings`; "before" = the tenth-run files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 46 | 46 | 78 | 78 | 77 | 77 |
| a label, but the words differ | 320 | 318 | 267 | 262 | 285 | 283 |
| no label | 1476 | 1478 | 1403 | 1408 | 1461 | 1463 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5436 | 4935 | 4205 | 3704 | 4208 | 3707 |
| library marks read | 704 | 704 | 731 | 731 | 908 | 908 |
| values given to undefined names | 1004 | 936 | 1121 | 1057 | 1119 | 1054 |
| J unit lines with the listing quote taken off | - | 348 | - | 348 | - | 348 |

Links gained: none. Links lost: none, in all three versions (compared by start address and names). The same run
without `--listings` (the mac fix and the refusal only) gives exactly the tenth-run counts and errors; there the
refusal names J12 `98END/` (the GET0..GET6 and GETS2 labels, 8 routines in K05 and L07, 9 in M06 with SWPMT) and
J20 `7ENDC/` (PIOCM), all "words differ" before.
The 501 fewer npl error records (L07) are all in J units, per unit: J20 216 -> 2, J09 126 -> 1 (the `@MAC` fault above,
not a gain), J25 44 -> 0, J23 20 -> 2, J22 205 -> 187, J21 58 -> 48, J08 15 -> 0, J17 13 -> 1, J11 8 -> 0,
J14 7 -> 0, J12 7 -> 3, J16 6 -> 0, J24 48 -> 42, J18 5 -> 0, J05 32 -> 29, J06, J07, J15, J19 one or two each.
Fewer names our mac leaves undefined (936 against 1004 in K05) because the units now define them themselves.

## Twelfth run: the end of an @MAC block, which the listings never print (2026-12-20)

**The fault (eleventh run).** No listing, version J or s3vs-4, prints the `@` line that ends an `@MAC` block, so in a
unit made from a listing every such block runs to the end of the file. In the J units: J09 (listing 09-CDR2 line 64),
J13 (13-MRES-SINI line 997), J24 (24-SYMBOLIC-DEBUGGER line 2429).

**How the listing shows a block (read line by line in all 18 `@MAC` blocks of the 70 listings).** An NPL line is
address + three blanks + text; the `@MAC` line is one of those. A line of the block is address + two blanks + text
(`112736  PTABL=*`), or has no address at all (the blank line after `@MAC`, `)9SCLC`, macro body lines). Examples:

    13-MRES-SINI.NPL                            24-SYMBOLIC-DEBUGGER.NPL
     997 112736   @MAC                          2429 131435   @MAC
     998                                        2430
     999 )9SCLC                                 2431 )9SCLC
    1000 112736  % LINE PRINTER COVERTING ...   2432 131435  )MCDEF MPRVT $FLG
     ...                                         ...
    1039 113007  )9RCLC                         2438 131435  )9RCLC
    1040 )9SLPL                                 2439 )9SLPL
    1041 113007   *"                            2440 131435   *"

**The rule, measured.** A block with lines in it ends with a `)9SLPL` line, at column 0 or after the address and
two blanks (PH-P2-CONFG-TAB line 117: `036274  )9SLPL`), and the next line is NPL text again. `)9SLPL` is the MAC
command that turns the listing of the source with addresses back on (`docs/npl/language.md`); it is MAC text, so it
belongs inside the block, and the `@` comes after it. A `*)9SLPL` NPL line (three blanks, J24 line 6) is not an end.
A block whose first printed line (after blank lines and lines with only an address) is already NPL text is empty: the
`@` comes straight after `@MAC`. Proof that the text after it was compiled as NPL: its addresses grow (09-CDR2: CBGET
at 065352, the next lines 065355, 065356 ...; RP-P2-MSYSU lines 712 and 754: LHTAG 134317, 134323 ...).
`mac_block_ends` over all listings: 18 blocks, 18 ends found, after every end the next line with text is NPL text:

| listing | @MAC line | end (the `@` goes after) |
|---|---|---|
| 09-CDR2 | 64 | 64 (empty block) |
| 13-MRES-SINI | 997 | 1040 `)9SLPL` |
| 24-SYMBOLIC-DEBUGGER | 2429 | 2439 `)9SLPL` |
| IP-P2-1 | 806, 2197 | 1645, 2688 |
| MP-P2-2 | 8 | 55 |
| MP-P2-PIOC-DRIV | 35 | 227 |
| PH-P2-CONFG-TAB | 23, 160 | 117 (`036274  )9SLPL`), 188 |
| PH-P2-MEMTOF | 249, 370, 387, 512 | 261, 384, 473, 712 |
| PH-P2-OPPSTART | 3573, 3716 | 3709, 3792 |
| RP-P2-MONCALLS | 1873 | 1889 |
| RP-P2-MSYSU | 712, 754 | 712, 754 (empty blocks) |

No listing prints a block's end, so the rule could not be checked against a printed `@`. The s3vs-4 units
(`clean-unit.py`) have the same fault in U06, U15, U24, U28, U29, U30, U37 and U38; they are what the real NPL
compiled for the unit comparison, so they stay as they are, and this run (like the eleventh) passes `--listings`
for J only.

Found, not fixed (other faults of the same kind, all in the listings):
- J09 line 939 and J24 line 13 print `% @MAC` at column 0 after `*)9RLPL` (listing turned off), followed by
  `)9SCLC`, MAC text in the two-blank form, `)9RCLC`, `% *)9SLPL`, `)9SLPL`. GUESS, NOT VALIDATED: with the listing
  off the source lines are printed as `% text`, so `% @MAC` is a real `@MAC` and `% *)9SLPL` the NPL line after the
  block. The units hold `% @MAC` (a comment), so these MAC lines go to our npl as NPL.
- 13-MRES-SINI lines 636-692: a block (`)9SCLC` ... `)9RCLC`, `)9SLPL`) with no `@MAC` line printed at all.
- `@LIB` is a different matter: the listings DO print `@ELIB` (of 146 `@LIB` lines in the J listings, 61 end at a
  printed `@ELIB`, 79 at the next `@LIB`, 6 at the end of the file). In 17-MRES-CDR2 the address column grows both
  after `@LIB CXCPU-,` (lines 292, 391, 453, 504, 594) and after `@LIB CXCPU` (lines 372, 438, 575, 634), so the real
  build compiled both. What the trailing comma does, and whether a new `@LIB` ends the one before it, is not
  measured (already open in `docs/npl/language.md`). That needs real-NPL probes and a change in our npl, not a work
  copy.

**Fixes in `kernel-match.py`** (tests seen failing first, in `test_kernel_match.py`: "@MAC ends: ..." four checks,
"listing quotes: an address column NPL-CLEAN left ..." one check):
- `mac_block_ends` finds each block's end in the listing as above; `add_mac_ends` puts an `@` line after the unit line
  that maps to it, in the work copy only (the unit file is not changed). A block with no end found stays open and is
  named on stderr (none in this run). `work_to_unit_lines` maps the compiled line numbers back to the unit's lines, so
  the line map still holds. `prelude-<v>.json` lists per unit `mac_ends_added` (unit lines the `@` was put after:
  J09 68, J13 1176, J24 2823); the match file has the same.
- `strip_listing_quotes`: NPL-CLEAN left the address on the two lines with two or three quotes (`""065352`, J09 line
  69; `"""131435`, J24 line 2803; both blank lines). The address now goes with the quotes. Without that, J09 line 69
  would have been read as NPL text `065352` once the block was closed.

**Results** (eleventh-run settings; "before" = the eleventh-run files, made before commit e92511bac, so this run
also holds the two- and three-quote fix):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 46 | 46 | 78 | 78 | 77 | 77 |
| a label, but the words differ | 318 | 320 | 262 | 266 | 283 | 285 |
| no label | 1478 | 1476 | 1408 | 1404 | 1463 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 4935 | 5010 | 3704 | 3779 | 3707 | 3782 |
| values given to undefined names | 936 | 965 | 1057 | 1083 | 1054 | 1080 |

Links gained: none. Links lost: none, in all three versions (compared by start address and names).
The 75 more error records are all J09's (L07: 1 -> 76; J13 0 and J24 42, the same as before). J09's NPL from line
69 on is now compiled as NPL again; its errors start at unit line 105 (`invalid declaration`) and are part of the
general stand-in work, not looked into here. Labels back in J09, words still differ (L07): M8OUT (033557) and B8OUT
(033561) differ at 033563, CBGET (074104, also named GETER) at its first word, MERRC (007570) at 007602. **Correction
to the eleventh run:** M8OIN and M88IW are not J09 labels; they are labels in J17 (`M8OINDV:` unit line 481,
`M88IWORD:` 492), inside its `@LIB CXCPU` regions, and still have no label (the `@LIB` matter above).

## Thirteenth run: our mac's listing now shows every pool cell (2026-12-21)

Same settings as the twelfth run (command under "Files"). Three changes since then in the tools the matcher drives:
our mac's `-L` listing now lists a `)FILL` pool cell whose name is not defined yet (35eb52e88; before, the row left
the cell out, so the row printed fewer words than it filled); our npl's line map after a source line of 128 characters
or more (19f20d96b; before, every later line was given the next line number, U21 from line 1180); our npl's `@LIB`
rules (d721d962b).

**How the matcher reads a listing row (checked in the code).** `parse_listing` takes a row's address and gives the
words after it the next addresses, one after another; a continuation row (a pool of seven words or more) is read with
its own address. Nothing in `kernel-match.py` made up for the old fault: no shift, no extra word, no special case for
`)FILL`. The words that are compared come from the assembled images (`.0.img`, `.1.img`), never from the listing; the
listing gives only the labels, where a block ends (`block_range`: the last address a row of the block fills), the
addresses of each source line, and the words written twice (`standin_overwrites`). So the old fault made some blocks
end too early: a pool cell at the end of a block was never compared. No code had to go, and none was changed.

**Results** ("before" = the twelfth-run files):

| | K05 before | K05 now | L07 before | L07 now | M06 before | M06 now |
|---|---|---|---|---|---|---|
| linked | 46 | 45 | 78 | 72 | 77 | 71 |
| a label, but the words differ | 320 | 321 | 266 | 272 | 285 | 291 |
| no label | 1476 | 1476 | 1404 | 1404 | 1461 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5010 | 5010 | 3779 | 3779 | 3782 | 3782 |
| values given to undefined names | 965 | 965 | 1083 | 1083 | 1080 | 1080 |

The prelude files are byte for byte the same as the twelfth run's; the `@LIB` change moved no error count.

Links gained: none. Links lost (13), each one an old link whose last pool cells had never been compared:

| version | routine (start) | unit | words before -> now | the word that differs, and why |
|---|---|---|---|---|
| K05 | CXCFR (021450) | U03 | 32 -> 33 | word 32: the `(XCSGM` cell. Ours 000000, image 101373. XCSGM is not defined in U03 and is not in SYMBOL-1-LIST; its value 101373 is in K05 FILSYS-SYMBOLS, which the matcher does not read, so it gets no value |
| L07 | CXCFR (021216, also YNREM) | U03 | 32 -> 33 | the same cell: ours 000000, image 101371 = XCSGM in L07 FILSYS-SYMBOLS |
| L07 | ICHAI (021716), OCHAI (021725) | U03 | 39 -> 40, 32 -> 33 | the `(RTACT` cell at 021765: ours 000000, image 013552 = RTACT in SYMBOL-1-LIST. RTACT is left undefined on purpose: XRTAC has the same value 013552, and `mac_defines` gives no value to a literal name when another literal of the unit has the same value (pool sharing, U20 5XACT, documented in the code) |
| L07 | 5RRTW (132352), 5XACT (132426) | U20 | 54 -> 60, 10 -> 16 | the pool row at unit address 000201 fills 9 cells; the old listing showed 3. The six left out were names not yet defined at the `)FILL`: SLOCK, IFM50, SUNLO (U20 never defines them; values only in SYMBOL-2-LIST, not read), XRTAC and RTACT (never defined; same value, as above), S500S (a prelude stand-in; its cell is 000000 in ours, not looked into). First word that differs: the `(SLOCK` cell, ours 000000, image 023706 = SLOCK in SYMBOL-2-LIST |
| L07 | DOTER (117407) | U21 | 23 -> 36 | not the mac change: the npl line map. U21 has a 128-character line (1179); before, the `)FILL` of DOTER was mapped to the line after its `RBUS`, so the whole 13-word pool was outside the block. Now it is inside, and word 33 is the cell of `"PMO61"`, a quoted name of U21 placed 16 (octal) words before DOTER both in ours and in the image; it points outside the compared range and PMO61 is in no symbol list, so the rule (address words only inside the range, or to a label with one value in the symbol list) refuses it |
| M06 | CXCFR (022776) | U03 | 32 -> 33 | `(XCSGM` cell: ours 000000, image 104672 = XCSGM in M06 FILSYS-SYMBOLS |
| M06 | ICHAI (023376), OCHAI (023405) | U03 | 39 -> 40, 32 -> 33 | `(RTACT` cell: ours 000000, image 014552 = RTACT (same value as XRTAC) |
| M06 | 5RRTW (133162), 5XACT (133236) | U20 | 54 -> 60, 10 -> 16 | `(SLOCK` cell: ours 000000, image 025437 = SLOCK in M06 SYMBOL-2-LIST |
| M06 | DOTER (120176) | U21 | 23 -> 36 | as in L07: word 33, the `"PMO61"` cell, image 120160 |

Every image word above was read against the symbol files: K05 XCSGM 101373, L07 101371, M06 104672; RTACT L07 013552,
M06 014552; SLOCK L07 023706, M06 025437. So these 13 were linked with words left out, not by fault of the words that
were compared. They stay unlinked by the rule as it stands.

Links kept, now with more words compared, all equal or allowed address words (the newly listed cells): K05 4
(MONIC, OKMON, MCCO, CRHEO), L07 11 (WSEG, WSEGX, BBREC, MONIC, OKMON, MCCO, PNW5S, INW5S, CRHEO, DECOM, DECOE),
M06 10 (as L07 without PNW5S and INW5S, with EMONI). Example, BBREC (U42, L07 117710): its pool row holds the two
forward cells `(BDBRE` and `(BDECH`; the old listing showed the row with no words, so 16 words were compared and the
`RBUS` line 707 had no address; now 18, both cells are addresses of U42 labels with one value (BDBRE 120106, BDECH
117770). MODIN and MODI1 (U18) compare the same number of words as before, but the addresses given to their source
lines 68, 163, 203, 216, 235 and 296 now have no holes (pool cells in the middle of the routine were not listed
before).

Open: SLOCK, IFM50, SUNLO (SYMBOL-2-LIST) and XCSGM (FILSYS-SYMBOLS) have one value in the version's other symbol
files, which `--symbols` does not read. Whether those files may give values is not decided here.

## Fourteenth run: the version's other symbol lists fill values, and only add (2026-12-21)

Same settings as the thirteenth run, plus every other symbol list of the version, given with `--symbols` once per
file after SYMBOL-1-LIST (command under "Files"). The rule for the other lists (`parse_symbol_lists`,
`compile_unit extra_values`, `mac_defines added`):

1. a name SYMBOL-1-LIST gives a value keeps exactly that value and treatment, even when another list gives a
   different one (the clash is listed in the match file, `prelude.names_with_several_values`, and takes nothing
   away);
2. a name not in SYMBOL-1-LIST at all takes a value from the other lists only when it has exactly one value across
   them;
3. such a value is used only for the names our mac leaves undefined (`mac_defines`: pool cells and word values). It
   never changes how the prelude declares a name: 41ITA (U42) stays the variable it was;
4. it is never put on a label of the unit itself (`NAME=*` in our MAC text). Found in this run: K05 U26 defines
   `XONRE=*`, SYMBOL-2-LIST has XONRE=043447; with that value given, the label was read at the value line and the
   U26 and U30 routines lost their labels (12 routines went to "no label"). SYMBOL-1-LIST names keep the old
   treatment (K05 U20 NSTOP, U37/J24 ERR, J16 MORET are still given their value), so the run-13 prelude files are
   reproduced byte for byte when only SYMBOL-1-LIST is given (checked, all three versions).

A first try took a name's value only when it had one value across ALL the lists, the base list included. That lost
links: LOGPH and 9ERR (SYMBOL-1-LIST) have a second value in XMSG-SYMBOL-LIST, PSTAT too, so their pool cells went
to 000000 (U14 MUDMA, BUSCD, U37 GERDV, ZCRAS, U04 SETIO); and names given a first value (41ITA, S500S, S500E ...)
became SYMBOL constants in the prelude instead of variables, which changed the code of U42 (MOVIT, SNDRE, GETPO,
SNDBU, BMTMO, CMSTY, CMESC, CMSDA, NOWTS, SNDRF: ours `LDX 24`, image `LDX I 24`) and the pool layout of U04
(MONIC, OKMON, MCCO, PNW5S, INW5S, EMONI). Rules 1 and 3 above remove all of those.

**The lists read** (NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/<v>`). All are text, one `NAME=octal` per line, the name
right-aligned (how many leading spaces differs by file). Lines with a comma name (`,ST=000007`), a
longer name (`CNVBYADR=055034`, N500 lists) and `@`/`)LINE` lines are not read, as before. Names counted with that line
form; "distinct" = different names in the file:

| file | K05 lines / distinct | L07 lines / distinct | M06 lines / distinct |
|---|---|---|---|
| SYMBOL-1-LIST (base, read before) | 5420 / 5420 | 7309 / 7004 | 7486 / 7174 |
| SYMBOL-2-LIST | 4268 / 4268 | 4905 / 4905 | 5044 / 5044 |
| FILSYS-SYMBOLS | 2918 / 2918 | 3585 / 3585 | 3692 / 3692 |
| RTLO-SYMBOLS | 3398 / 3398 | 3303 / 3303 | 3348 / 3348 |
| N500-SYMBOLS | 5388 / 5388 | 7147 / 7147 | 7240 / 7240 |
| N5000-SYMBOLS | - | - | 7303 / 7303 |
| XMSG-SYMBOL-LIST | - | 2136 / 2136 | 2108 / 2108 |
| not read: LIBRARY-MARKS (the marks, `--marks`) | 758 mark lines | 784 | 953 (and 5 `NAME=octal` lines) |
| not read: `l07-kallsyms.txt` (L07 only) | - | 15799 lines `0xADDR T NAME`, hex; not a list of the build | - |

No file lists one name with two values inside itself. Across the lists of a version:

| | K05 | L07 | M06 |
|---|---|---|---|
| names in all lists read | 13474 | 16506 | 16857 |
| names with more than one value | 413 | 400 | 898 |
| of these, in SYMBOL-1-LIST (kept as before) | 195 | 191 | 233 |
| names added from the other lists (one value there, not in SYMBOL-1-LIST) | 7836 | 9293 | 9018 |
| added names our mac was given in some unit (`values_from_extra_lists`) | 362 | 365 | 337 |
| values given to undefined names (13th run -> now) | 965 -> 1419 | 1083 -> 1532 | 1080 -> 1496 |

Most clashes pair an ND-500 list with an ND-100 one (K05: 108 names N500 + SYMBOL-1, 101 N500 + SYMBOL-2; M06: 472
N500 + N5000). Every clash, with each value and its files, is in `prelude.names_with_several_values` of the match
file.

**Results** ("13th" = the thirteenth-run files):

| | K05 13th | K05 now | L07 13th | L07 now | M06 13th | M06 now |
|---|---|---|---|---|---|---|
| linked | 45 | 51 | 72 | 77 | 71 | 76 |
| a label, but the words differ | 321 | 315 | 272 | 267 | 291 | 286 |
| no label | 1476 | 1476 | 1404 | 1404 | 1461 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5010 | 5010 | 3779 | 3779 | 3782 | 3782 |

No link of the thirteenth run is lost. Links gained (16), each with the cell that differed before and the added name
whose value it now holds (image word = the list value, checked):

| version | routine (start) | unit | words | the cell, before 000000 in ours |
|---|---|---|---|---|
| K05 | CXCFR (021450) | U03 | 33 | word 32, `(XCSGM` = 101373, FILSYS-SYMBOLS |
| L07 | CXCFR (021216, also YNREM) | U03 | 33 | word 32, XCSGM = 101371, FILSYS-SYMBOLS |
| M06 | CXCFR (022776) | U03 | 33 | word 32, XCSGM = 104672, FILSYS-SYMBOLS |
| K05 | GCPUD (024415) | U04 | 19 | word 1: ours 173400, image 173772: the byte operand -6 = 5CPUN 177772, in K05 only in N500-SYMBOLS (in L07 and M06 SYMBOL-1-LIST has it) |
| K05 | GETC5 (024440) | U04 | 11 | word 3: ours 173400, image 173406: byte operand 6; U04's added names with value 6: X5PRO (N500-SYMBOLS). Which name the word holds was not read from the source |
| K05 | BDTCH (106451), BM8OU (106471), BB8OU (106473) | U42 | 115, 99, 97 | the pool cell at 106620: BOSWT = 020255, SYMBOL-2-LIST |
| L07 | BDTCH (122245), BM8OU (122265), BB8OU (122267) | U42 | 115, 99, 97 | the cell at 122414: BOSWT = 017715, SYMBOL-2-LIST |
| M06 | BDTCH (122763), BM8OU (123003), BB8OU (123005, also F2601) | U42 | 115, 99, 97 | the cell at 123132: BOSWT = 021457, SYMBOL-2-LIST |
| L07 | DMCCU (150011) | U16 | 15 | word 11: DMWCP = 127431, SYMBOL-2-LIST |
| M06 | DMCCU (152326) | U16 | 15 | word 11: DMWCP = 132125, SYMBOL-2-LIST |

**Still not linked, from the thirteenth run's list:**

- 5RRTW, 5XACT (U20, L07 and M06): the `(SLOCK`, `(IFM50`, `(SUNLO` cells now hold their SYMBOL-2-LIST values. The
  first word that differs is now the `(RTACT` cell (L07 132443: ours 000000, image 013552). The equal-value rule,
  below.
- ICHAI, OCHAI (U03, L07 and M06): the `(RTACT` cell, the same rule.
- DOTER (U21): the `"PMO61"` cell, unchanged; PMO61 is in no symbol list of any version (searched all files).

**S500S's 000000 cell (U20, L07).** U20's prelude declares S500S as a stand-in variable (`INTEGER S500S`), so our
MAC text has `S500S=*;0` at unit address 000000, and the `(S500S` cell holds 000000: the address of the unit's own
word 0 (an address word, it moves with the unit). The image cell (132445) is 115542 = S500S in L07 SYMBOL-2-LIST.
Rule 3 keeps the declaration as it is, so the cell stays an address word; whether the link rule then accepts it
(an address to a label with one value) is not reached, because the `(RTACT` cell before it already differs.

**The equal-value rule (RTACT, XRTAC), read again.** Added in the eighth run (fdb542bce; this page, "Fixes", and
fix 4 of the ninth run): a name in a literal `(NAME` is left undefined when another literal of the unit has the same
value, because our mac then puts both into one pool cell. Read in the L07 image, 5XACT's pool: 132440 023706
(SLOCK), 132441 022704 (IFM50), 132442 024041 (SUNLO), **132443 013552, 132444 013552** (XRTAC and RTACT, two
cells with the same value), 132445 115542 (S500S). So the real build keeps two cells for two names with equal
values, and our mac, with both given, would keep one: the rule is right to refuse the value, and the links stay
refused. Not changed. What would link them is our mac keeping one pool cell per name for a name not yet defined at
the `)FILL`, as the real MAC evidently does here: a change in `src/mac`, not in this tool; not done here.
One correction to the record: the eighth-run text and the `mac_defines` comment say "S500S=13552". In L07 S500S is
115542 (SYMBOL-2-LIST) and SYMBOL-1-LIST does not have it; 013552 is XRTAC and RTACT. GUESS, NOT VALIDATED: the
case behind the rule was the XRTAC/RTACT pair, and the name was written down wrong. The rule itself does not depend
on which name it was.

**Names filled from the other lists** (for the carving work): every added name our mac was given in some unit, with
its value, the list it came from, the units, and the linked routines of those units, is
`values_from_extra_lists` in `prelude-<v>.json` and in `match-<v>.json` (K05 362, L07 365, M06 337). By list: K05
SYMBOL-2-LIST 301, N500-SYMBOLS 56, FILSYS-SYMBOLS 4, RTLO-SYMBOLS 1; L07 SYMBOL-2-LIST 357, N500-SYMBOLS 4,
FILSYS-SYMBOLS 4; M06 SYMBOL-2-LIST 330, N500-SYMBOLS 4, FILSYS-SYMBOLS 3. A name from an ND-500 list (N500-SYMBOLS)
is given only when no ND-100 list has it; 5CPUN (K05 GCPUD) is one such value that the image confirms.

## Fifteenth run: a literal name defined after its use gets a pool cell of its own (2026-12-21)

Same settings and command as the fourteenth run. What changed: `src/mac` (one BRF word class, below) and the
equal-value rule of the eighth run (`mac_defines`).

**The real MAC's pool-cell rule, measured.** Eight MAC texts were assembled by the real MAC on the ND-100 oracle
(`ORACLE_MAC=2 tools/oracle/run-probes-npl.sh`, own output folder; each text ends with `%`, `)LINE`, `%`, as the npl
texts do; without that ending the real MAC stopped with `I/O-ERROR NO SUCH PAGE`). The BRF files were read group by
group. `LDA (XRTAC` and `LDA (RTACT` with `XRTAC=13552`, `RTACT=13552`:

| text | real MAC: pool cells | ours before | ours now |
|---|---|---|---|
| both names defined before their use | 1 (LF 013552) | equal | equal |
| both defined after the `)FILL` | 2 (LR 000000 each, filled in later) | equal | equal |
| both used first, defined between the use and the `)FILL` | 2 (LR 013552 each) | 2, but LF: **differs** | equal |
| `(13552` and `(XRTAC`, XRTAC defined before | 1 | equal | equal |
| XRTAC defined before, RTACT after the `)FILL` | 2 | equal | equal |
| `(XRTAC` twice, defined after the `)FILL` | 1 | equal | equal |
| `(13552` and `(XRTAC`, XRTAC defined after the `)FILL` | 2 | equal | equal |
| both defined before, `(XRTAC`, `(RTACT`, `(XRTAC` | 1 | equal | equal |

So: a literal whose value is known at its use is pooled by value, with every other such literal of that value. A
literal whose name is not yet defined at its use gets a cell per name, shared only with later uses of the same name.
The cell count of ours was right in all eight. The one difference was in the BRF only: a cell of the third row was
written as LF by ours and as LR (value as it is) by the real MAC. Fixed in `cmd_fill` (`src/mac/src/mac_cmd.c`): an
absolute value is written as the real MAC does for a name still undefined at its use; a label stays LR (+1) as before.
Test: `src/mac/tests/test_mac.c` [33], the real MAC's bytes for rows 1 to 3; row 3 failed first. mac_unit 803 of 803,
mac_brf 622 of 622 pairs; all eight texts byte-equal to the real MAC after the fix. The image words do not change
(the value is the same).

**The real NPL-1896D**, two sources (`CALL XRTACT; CALL RTACT` with both names undeclared, and with `SUBR XRTACT,RTACT;
RBUS` first): both write `JPL I (XRTAC` and `JPL I (RTACT`, one literal line per name. Nothing else in the NPL output
makes two cells; the two cells of 5XACT's pool come from the MAC rule above.

**The record corrected.** The eighth-run text and the old `mac_defines` comment said "S500S=13552". Checked in the
lists: in L07, S500S is 115542 and only in SYMBOL-2-LIST; XRTAC and RTACT are both 013552 in SYMBOL-1-LIST. The case
was XRTAC/RTACT (they share a cell, so the next cell, `(S500S`, is one place lower). The comment is corrected.

**The prelude change** (`mac_defines` with `after`, `literal_only_names`, `lines_after_unit`). In the image, XRTAC and
RTACT have two cells, so in the real build they were not defined where the unit uses them. A name the equal-value
rule refused, and whose every use in the MAC text is `(NAME`, now gets its value on a new line `*NAME=octal; ...`
after the unit's last RBUS (so after its last `)FILL`), not none at all. The prelude lines are not changed. A value
placed there is not read as a label of the unit. `prelude-<v>.json` holds these lines per unit as `after_rbus` (the
number of the RBUS line in the compiled text, and the lines). A name with any use outside a literal stays refused, as
before: a forward reference in that other use was not measured. Those names are listed per unit as
`literal_names_refused`. Names with a value no other literal has keep their place at the start: before or after,
they get a cell of their own.

Values now put after the unit (K05 18 in 12 units, L07 15 in 8, M06 13 in 7):

| version | unit: names |
|---|---|
| K05 | U03, U04, U13, U23, U30, U39, U44: ERRFA; U14: PSTUP, BUSY, STUPR; U20: X5MCS; U21: ALTOF, ERRFA, SINAL; U37: ERRFA, SINAL, GET6; U43: RBPUT |
| L07 | U03, U20, U26: RTACT, XRTAC; U06: XRTAC; U14: ERRFA, PSTUP, BUSY, STUPR; U21: ALTOF, SINAL; U36: GET0; U37: SINAL |
| M06 | U03, U20, U26: RTACT, XRTAC; U06: XRTAC; U14: PSTUP, BUSY, STUPR; U21: ALTOF, SINAL; U37: SINAL |

Still refused, because the name is also used outside a literal: K05 U06 BUSY, ERROR; U20 A5XMS, B5XMS, DVIO, NOUTS;
U37 ALTOF. L07 and M06: U06 BUSY, ERROR, RTACT; U20 A5XMS, B5XMS, DVIO, NOUTS; U30 MSDPT; U37 ALTOF. So the
equal-value rule is not removed; it now covers only these names.

**Results** ("14th" = the fourteenth-run files; a run of the fourteenth-run tool with today's build gave the
fourteenth-run match files byte for byte):

| | K05 14th | K05 now | L07 14th | L07 now | M06 14th | M06 now |
|---|---|---|---|---|---|---|
| linked | 51 | 53 | 77 | 82 | 76 | 80 |
| a label, but the words differ | 315 | 313 | 267 | 262 | 286 | 282 |
| no label | 1476 | 1476 | 1404 | 1404 | 1461 | 1461 |
| other (image not loaded) | 73 | 73 | 76 | 76 | 73 | 73 |
| npl error records | 5010 | 5010 | 3779 | 3779 | 3782 | 3782 |

No link lost; no other routine's result or reason changed. Links gained (11), each with the cell that was 000000 in
ours and now holds the image word:

| version | routine (start) | unit | the cell |
|---|---|---|---|
| K05 | PNW5S (024155), INW5S (024161) | U04 | 024314: ERRFA = 000002 |
| L07 | ICHAI (021716), OCHAI (021725) | U03 | 021765: RTACT = 013552 |
| L07 | 5RRTW (132352), 5XACT (132426) | U20 | 132443: XRTAC = 013552 (the second cell, 132444, RTACT) |
| L07 | COSPS (054760) | U14 | 055001: ERRFA = 000215 |
| M06 | ICHAI (023376), OCHAI (023405) | U03 | 023445: RTACT = 014552 |
| M06 | 5RRTW (133162), 5XACT (133236) | U20 | 133253: XRTAC = 014552 (and RTACT after it) |

The `(S500S` cell of 5XACT (L07 132445), an address word in ours (the fourteenth run), was accepted by the link rule.
DOTER (U21) is still not linked: the `"PMO61"` cell, as before.

## Files

The match, sample and prelude files hold the fifteenth run (`--corpus --define-undefined --listings`, every symbol list); all mode `uses`, with marks;
earlier runs' files are in git history.
`prelude-<v>.json` is new (above). Since the tenth run its lines also hold the values given to names our mac
leaves undefined, as MAC text `*NAME=octal` at the end of a line, every line 127 characters or fewer. `prelude_kinds` and `prelude_conflicts` in each match file give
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
      --symbols <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT \
      --symbols <every other *.SYMB.TXT of <v> but LIBRARY-MARKS, one --symbols each> --prelude uses \
      --prelude-out prelude-<v>.json --corpus --define-undefined \
      --listings J:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL

## Open

- Whether the version J units should get a version's marks at all (PANEL, above).
- The names the equal-value rule still refuses (fifteenth run: BUSY, ERROR, RTACT in U06, A5XMS, B5XMS, DVIO, NOUTS
  in U20, MSDPT in U30, ALTOF in U37): they are also used outside a literal, and how the real MAC assembles such a use
  when the name is defined only later was not measured.
- The words that still differ (about 270-290 per version). Since the fourth run each name gets the
  kind its uses need; for stored-only and read-only names the uses do not decide the kind, and a
  choice per name (not one rule for all) is not tried.
- The missing pass-1 declarations and compiling the units in build order: without them most words
  differ.
- 724-772 routines per version have no source label: most are in parts with no NPL source
  (file system, command processor and the rest in NDInsight `NPL-COVERAGE-AND-GAPS.md`); NOT
  counted per part.
