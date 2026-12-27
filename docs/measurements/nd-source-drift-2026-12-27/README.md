# Where the 8 largest runs of "mark block" and unexplained words start (2026-12-27)

Follows `../nd-source-remaining-2026-12-27/README.md`, last section. There, 4,792 words were put next to a
library-mark block that is not their cause, and 3,192 words had no cause. Here the 8 largest runs of those two
classes are walked back to the first word where our words and the L07 image part, and that word is read.

**How it ran.** One Release build of the working tree at commit a10f562ac (a new folder under WSL `/tmp`, deleted
after). `../nd-source-all-units-2026-12-26/all_units.py --only U06 U15 U20 U30 U31`, J units in the corpus, every npl
call under `ulimit -v 2000000` and `timeout 60`. Result: U06 2249/3694, U15 917/1096, U20 2915/5135, U30 4892/7303,
U31 741/1361 equal words, the same as `table-4061f.txt`. The runs: the words of `account-4061f.json` in class
"2 option block" or "unexplained", next to each other in one label group (gaps of at most 8 words), largest first.
Each run was read with `drift.py` (new, below) and by reading our MAC text, our listing and ND's listing.

## The answer

| # | Run (unit, group, first word, words) | First word where ours and L07 part | Cause, in plain words | Class |
|---|---|---|---|---|
| 1 | U06 IP-P2-1 g8, 047606, 640 (`*"8DBUG`) | 047606 `STF I (9TREG`: ours `031127`, L07 `031124` (the literal cell 3 words further on in ours) | The @MAC block holds `UIOX RSTAT`, then the 3 lines `LDT HDEV ,B` / `AAT RSTAT` / `IOXT`. Those 3 lines are the macro's own expansion that ND's listing prints under the macro line, at the same addresses (listing 047215, 047215, 047216, 047217). Our source kept them as text, so our mac writes UIOX's 3 words and then the same 3 words again (047613-047620). The literal cells after the code move 3 later, so the first different word is the first reference to a cell. U06's listing has 3 `UIOX RSTAT` lines (047215, 047731, 050100). | build-file macro (the macro's printed expansion kept as source text) |
| 2 | U06 g2, 044506, 424 | 044506 `JAZ`: displacement ours 21, L07 23 | The literal pool of line 324 (`*)FILL`, 044524) has 2 more cells in L07: 005307 and 046153, at the front. The image words that use them are 044440 `LDA I *52` and 044442 `JMP I *51`, ND's listing line `CTRMAGT:` / `*"8MT1+8MT2+8MT3+8MT4 8DTMT` at 044440. So L07 puts the cells of CTRMAGT's 3 words into this pool; ours does not. Why ours has no such cells there: not read. | literal-pool cell count |
| 3 | U31 PH-P2-RESTART g2, 033557, 284 (`*"8BEX1`) | Before the group: our MAC line 601 (NPL line 427) | The source line is `*"8N500; 60  ;"` (ND's listing 032510: one word, then 032511; the next lines `*"8CP55; 560 ;"` and so on are the same form). That is a one-line form: the text between the `;` is assembled only when the mark expression is true, and the line closes itself. Our mac (`src/mac/src/mac_stmt.c`, the `"` line branch) takes the whole rest `8N500; 60  ;` as the mark expression of an open block, finds it false, and assembles nothing until the next `"` line, MAC line 1027 `"8FLMN`. So SETPTABL's code (L07 033272-033370) has no words in ours; our label group SETPT is placed by SETPTABL's L07 value, 033272, and our `GO BYP1` lands where L07 has `"XSBFIELD"=:B`. No equal words at any shift of +-16 in the first 32. | our mac does not know the one-line mark form `"EXPR; TEXT;"` (none of the five classes) |
| 4 | U20 MP-P2-N500 g40, 143605, 262 (`*"8N500 8MTRA`) | 143445, the first word of the group: `STX I (CMSGA` ours displacement 96, L07 98 | Two things. (a) The cells after the block are 2 words further on in L07 (every literal reference in the block is 2 off); L07's block is 8 words longer (`blocks-4061f.txt`); which words: not read. (b) At 143467, 143472, 143475, 143477 our words are wrong (`123551` for `JMP ,0002`, L07 `124024` JMP *20). Our MAC text kills the local labels (`)KILL ,0001 ,0002 ...`, MAC line 4768), then jumps forward to `,0002` (line 4792), defined later at line 4814. Our mac takes the killed old value: `123551` is JMP with displacement -227 octal, to 137705, which is the old `,0002=*` of MAC line 3168 in our listing. The displacement does not fit and runs into the instruction bits. | (a) not read; (b) our mac: a forward reference to a local label after `)KILL` takes the killed definition (none of the five classes) |
| 5 | U20 g2, 133137, 245 (`*"8N500` line 429) | 133137 `JPL I (LOWAC`: displacement ours 24, L07 25 | The pool of line 684 (`GO FAR 500H2; *)FILL`) has the cell 052047 in L07 at 133156 and ours has none. The word that uses it is 133067 `ADD I *55`, ND's listing `*NNC05, CNVBYADR`: the second word of the CNVBYADR build-file macro (`../nd-source-remaining-2026-12-27` README, class 3: `ADD I (052047`). Our mac writes one word 000000 for the macro and no cell, so every cell after it in this pool is 1 later in L07, and the words that use them differ. | build-file macro (its literal cell) |
| 6 | U30 PH-P2-OPPSTART g22, 052313, 192 | 052313 `ADD I (DTSLP`: displacement ours 28, L07 34 | The pool of line 2667 (`GO FFLTYPE; *)FILL`, 052346) has 10 cells in L07, 7 in ours. L07's order is first use in the code: RTSTART, then 031041, 030505, 000017, 5, GTSLTAB, GLTMBANK, DTSLPRTAB, NXRTP, RTEND. The 3 cells ours lacks are used by 052227 `LDT *80`, 052241 `LDT *71`, 052257 `AND *58`, all after ND's listing line `*"-8BACS` (052226), which is assembled in L07 (its rows carry words). The marks file has `^8BACS` (line 347), and our mac reads `-NAME` as NOT NAME, so the block is off for us. That our block is off here: GUESS, NOT VALIDATED (our listing at those lines not read). The same `-NAME` form was found off in ours and on in L07 in U02 (`*"8N500 8F5UD -8MTRA`, `../nd-source-lib-units-2026-12-27/README.md`). | library marks: the `-NAME` term (build-file side). What `-` means to the real MAC: GUESS, NOT VALIDATED; a real-MAC probe would settle it |
| 7 | U06 g0, 044132, 191 (`*"8MT1`) | 044104, before the run (the walk stopped at 8 equal words in between): ours `SAA -10` (170766), L07 `LDA (177766` (044033) | NPL line 182 `FELS: "LP5MF"-"MFUNC"+B=:B`. The prelude has `SYMBOL LP5MF=177766`, so our npl knows the value and loads it as an immediate (SAA -10, one word, no cell). L07 loads it through a literal cell holding 177766 (044137). One cell more in L07's pool of line 191; every reference to the pool after it is 1 off, and the cells are 1 later. | wrong declaration kind: the image word at a `"NAME"` load is a literal-cell load, so the rule would give LP5MF a declaration without a value our npl can use as an immediate (kernel-match.image_kinds on that word). That real NPL never uses SAA for a quoted name: GUESS, NOT VALIDATED (no real-NPL probe run) |
| 8 | U15 MP-P2-2 g3, 072167, 166 (`*"8MPRF`) | 072167, the first word of the group: `LDA (5055` ours `LDA *-110` (cell at 072057, before the code), L07 `LDA *60` (cell at 072263, after it) | Ours finds the literal cells for ENT14's code 110 words back, in a pool before ENT14; L07 puts them in the pool after. Our MAC text has `(5055` first at line 845 (ENT14 itself), so it is not a cell reused from earlier code under the same text. What the cell at 072057 is in ours: not read. Separately, at 072207 L07 has other code after `*"8DIR` than ours (a second difference, not read). | unknown |

## What this says about the two classes

- None of the 8 runs starts at the mark block that `account.py` named. The block's words differ because the code or
  the literal cells before or in it are already off.
- 4 runs (2, 5, 6, 7) are a literal pool with a different number of cells. The cells
  come from: the CNVBYADR macro's cell (5), the -8BACS block's code (6), a quoted name loaded as an immediate (7),
  CTRMAGT's cells (2, not read further).
- 2 runs are defects of our mac, not of the source or the prelude: the one-line mark form `"EXPR; TEXT;"` (3), and a
  forward jump to a local label after `)KILL` (4b). Both are read in our listing; neither has been checked with a probe
  on the real MAC (only ND's listing and the image, which show what the real build did).
- 1 run is source text that is not source: the listing's printed macro expansion (1).

Not done (measure only): no fix, no probe on the real NPL-1896D or the real MAC (the 2-hour cap went into reading the
8 runs). Each "GUESS, NOT VALIDATED" above is the next probe.

## Files

- `drift.py` (new): from a run's first different word, walks back to the parting word, scans shifts of +-16, prints
  ours and the image decoded with our MAC and NPL lines and ND's listing line at the same L07 address; `--refs ADDR`
  lists the image words that point at a literal cell. Reuses `../nd-source-remaining-2026-12-27/` `account.py`
  (compared_prelude, HEAL, its loaders), `macros.py` (listing_lines, l07_distance, prel_target) and `places.py`
  (the shifts decoder); copies none of them.
