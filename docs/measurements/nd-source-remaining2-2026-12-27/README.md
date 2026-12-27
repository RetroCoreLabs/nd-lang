# Every different word of ND's 45 NPL units, by cause, with the rebuilt build macros (2026-12-27)

Follows `../nd-source-remaining-2026-12-27/README.md` (classes) and `../nd-source-drift-2026-12-27/README.md`
(parting words). Question: with the rebuilt build-file macros
(`../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC`), put every different word into a class again, and read
where the 10 largest runs of different words start.

**How it ran.** One Release build of the working tree at commit 26e5c8001 (a new WSL `/tmp` folder, deleted after;
every npl and mac call under `ulimit -v 2000000` and `timeout 60`). `../nd-source-all-units-2026-12-26/all_units.py`
on all 45 units, J units in the corpus, `--build-macros` the file above, `--rounds` default (20): **66,208 of 76,656
words equal, 10,448 different** - the same totals as the commit d15b78951 section of
`../nd-source-all-units-2026-12-26.md`. Then, unchanged: `classify.py`, `errs.py`, `groups.py`, `account.py`,
`table.py`, `drift.py`.

Two scripts of earlier folders no longer fit, and are run through small helpers in this folder (nothing copied):
- `with_macros.py`: errs.py, account.py and drift.py have no `--build-macros`; their `--mac` goes to
  `place.assemble`, which takes `[mac, MAC texts in front]`. The helper makes argparse give that list, so their
  listings are the text all_units.py compared. Its `--set` replaces account.py's `MACROS` with the 5 macros left out
  of the rebuilt file (LDXCM ILDXC ILDXS STACM STZCM) and `CNV` with nothing, so class 3 holds only those 5.
- `drift_fit.py`: drift.py calls `macros.l07_distance(rows, i, values)`; commit 882427f96 changed it to
  `l07_distance(dist, i)`. The helper gives drift's macros module an adapter with the old form.
- `runs.py` (new): the runs of different words of any class (class 5 left out), gaps of at most 8 words.

## Table 1: every different word by class

| Class | Before the macros (4061f1337) | Now (26e5c8001, macros in) | How sure |
|---|---|---|---|
| 1 after an npl error | 835 | 1,037 | measured (records); by group: other 454, field after a period 201, source damage 195, name in no list 91, store width 35, quoted field or store 28, name not in prelude 23, MAC conditional line 10 |
| 2 CAMAC block (U43, U37) | 14 | 14 | measured |
| 2 other library-mark block | 4,792 | 3,761 | position only; disproved for every block read (earlier README and the runs below) |
| 3 build-file macro, the 5 left out | 3,329 (all macros) | 343: LDXCM 258, ILDXS 30, STACM 30, STZCM 21, ILDXC 4 | measured (the word's own line or nearest cause) |
| 4 name in no list | 1,320 | 1,310 (IFILL 565, SCSWD 88, USSLO 77, DCTAG 67, ...) | measured (undefined names) |
| 5 unit not placed (U01, U03, U24) | 1,302 | 1,302 | by name in account.py |
| unexplained | 3,192 | 2,681 | no cause event |
| **All different / compared** | **14,784 / 75,132** | **10,448 / 76,656** | |

Per unit: `table.txt`. Class 1 grew by 202 while all macros' words fell out of class 3: account.py takes the nearest
event, so words that used to sit after a macro now sit after an error record (not read word by word).

## Table 2: the 10 largest runs, and where each first parts from L07

`runs.txt`; read with `drift.py` (`drift.txt`, `at.txt`, `refs.txt`), our MAC text and listing, and ND's listing.

| # | Run (unit, group, first word, words; account's classes) | Parting word | Cause, in plain words | Class |
|---|---|---|---|---|
| 1 | U06 g1, 044506, 424 (mark block 421) | 044506 `JAZ`: ours `*21`, L07 `*23` | The same run as #2 of `../nd-source-drift-2026-12-27`: the pool of line 324 has 2 more cells in L07, used by CTRMAGT's words at 044440 (`*"8MT1+...8DTMT`). Why ours has none: not read | literal pool (cause not read) |
| 2 | U36 g0, 123664, 341 (npl error 340) | 123664 `LDA (ALFUN`: ours `*43`, L07 `*47` | Lines 135-139: `@LIB CXCPU` / `*IOF` / `CALL NW9ERR` / `*ION` / `@ELIB` / `@LIB CXCPU-,` / `GO RETXIT`. L07 has the 3 words of the `@LIB CXCPU` block (123677 IOF, JPL I, ION) and the `CXCPU-,` block's JMP. Ours has only the JMP. Both blocks written is the open point of `../npl-lib-blocks-2026-12-20.md` section 5 (RP-P2-MON-ADP and J17 show both; no single compile with the measured rules gives both) | library @LIB block: how the build wrote both blocks is not known (not an npl error) |
| 3 | U06 g7, 050237, 309 (mark block 235) | 050240: ours `JMP FINI`, L07 `000000` | ND's text, inside @MAC: `PIOOUTINT,` alone on its line, then `JMP FINI`. **The real MAC writes a word 000000 for a line that holds only `LABEL,`; ours writes no word.** Proved: probe `probes/XL01.mac` on the real MAC (FMAC-1408D, ND-100 oracle lane, `ORACLE_MAC=2 tools/oracle/run-probes-npl.sh`), 0 diagnostics: words `170401 000000 170402 170403 000000 170404 146142` (`probes/XL01.groups`); ours on the same text: no word after `PIOOU,` and after `X4,` | **mac difference, proved** |
| 4 | U31 g2, 033650, 300 (mark block 300) | 033556 (first different word before the run): ours `SAA 73`, L07 `LDA I (73` | Line 715 `LGCOLDSTART; CALL LOGPH`. The prelude has `SYMBOL LGCOL=73`, so our npl loads 73 as a number. L07 loads the word at address 73 through a literal cell holding 73: LGCOLDSTART is a variable at 73. The extra cell (033657) moves every cell after it | declaration kind: a bare name that the image loads with `LDA I (V` is an INTEGER at V, not a SYMBOL with value V. Whether kernel-match's image rules already know that word: not read |
| 5 | U26 g5, 105454, 293 (mark block 161, name 132) | 105454, the group's first word; no equal word at any shift of +-16 | Group 5 (`WR500:`, ND's listing 055756) is compared at 105454, while groups 4 and 6 of U26 are at 055725 and (wrongly too) 176302. L07 at 105454 is other code | placement (why all_units placed it there: not read) |
| 6 | U20 g33, 143563, 282 (mark block 275) | 143563 `STA I (DISID`: ours `*44`, L07 `*46` | The same group as #4 of `../nd-source-drift-2026-12-27`: (a) the cells are 2 later in L07, the `*"8N500 8MTRA` block is 8 words longer in L07 (which words: not read); (b) the jumps to `,0010`... after `)KILL` take the killed definition in ours (`123505` where L07 has `JMP *44`) | (a) not read; (b) not a mac difference: tests/mac/mark MM05 and MM09 show the real MAC jumps the same way; in U20 the `)KILL` sits inside the `"8N500 -8F5UD` block that is off in our build (see the B48 report) |
| 7 | U39 g2, 131436, 259 (mark block 258) | 131436 `JMP MSIN0`: cells 1 later in L07; first cause 131316 | Line 989 `X500DF+"X5BACTIVEQ-X5NACTIVEQ"=:MSQLINK`. Prelude: `SYMBOL X5BAC=22`, `SYMBOL X5NAC=2`; ours `AAA 20` (one word, no cell), L07 `ADD (20` through a cell (131444 holds 000020) | declaration kind: a quoted name the image loads through a literal cell is not a SYMBOL; QX01 (commit d15b78951) shows a quoted DISP INTEGER gives a literal load, so DISP INTEGER is the rule's kind (that X5BAC/X5NAC are DISP INTEGER in ND's source: GUESS, NOT VALIDATED) |
| 8 | U30 g9, 045014, 224 (name 210) | 045014, a cell of the pool of line 1632 (`GO FILL2; *)FILL`) | Ours 074613 (BDISK's value), L07 074436 (EN999's value); next cell ours 000000, L07 102020 (no L07 list name has that value). The pool's cells are other names, or in another order, in L07 | literal pool (order or content; cause not read) |
| 9 | U30 g5, 043156, 219 (npl error 128) | 043156 `STZ ,X I (TMMAP`: ours `*58`, L07 `*32` | Ours is 26 words longer before the pool. In the group our npl refuses `CSVXX.HDLCSELECTION` ("ERROR IN EXPR -HDLCS-", 6 records): the prelude has `INTEGER HDLCS`, and ND's listing compiles the line (043221). HDLCS is 000000 in SYMBOL-2-LIST | declaration kind: a name used after a period (`X.NAME`) must be a field (DISP), not INTEGER |
| 10 | U31 g1, 035457, 218 (unexplained) | 035231, the group's first word; no equal word at any shift | Group 1 (`CLADV:`, ND's listing 032516) is compared at 035231, after group 2 (033272); L07 holds text there (071162, 067562, 061557 are letter pairs) | placement (why: not read) |

## What this says

- Runs 2-10 do not start at the mark block account.py named; the class is position only.
- Proved on the real tools: one mac difference (run 3, `LABEL,` alone on a line writes a word).
- Declaration kinds that a rule could decide from the image: 3 runs (4, 7, 9), each named above.
- Placement: 2 runs (5, 10). Literal pools with the cause not read: 3 (1, 8, 6a).
- The @LIB both-blocks question (run 2) is the known open point, not a fault of our npl.

Not done (measure only): no fix; runs 1, 6a, 8 not read further.

## Files

- `with_macros.py`, `drift_fit.py`, `runs.py` (new helpers, above).
- `result-L07.json` (all_units.py), `classify.txt`, `errs.json`, `groups.txt`, `account.json`, `account.txt`,
  `table.txt`, `runs.txt`, `drift.txt` (the 10 runs), `at.txt` (drift at 131316, 033556 and three repeats),
  `refs.txt` (who uses cells 131444 and 033657).
- `probes/XL01.mac` (the probe), `XL01.log` (the real MAC's console), `XL01.groups` (its BRF words).
