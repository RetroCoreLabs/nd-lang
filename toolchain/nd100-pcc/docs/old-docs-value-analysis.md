# Value analysis of the documents in `docs/old/`

Purpose: give Ronny a verdict per file so each can be brought back, kept, or
deleted. The 58 files in `docs/old/` are the 54 hand-written documents that
were at the top of `docs/` plus the four working notes that were at the
repository root, all unchanged. Full per-file evidence (dates, accuracy checks
with line numbers, references) is in `documentation-inventory.md`; this file
only carries the verdict and the reason.

Three verdicts are used:

- **BRING BACK**: still correct and useful as a current reference; move to
  the top of `docs/` (with the small correction named).
- **HISTORY**: unique evidence of how the port was made, but not a current
  reference; keep in `old/` (or a folder Ronny chooses) and never edit.
- **DELETE**: nothing in it that is not in git history, in another file, or
  in the new documents; safe to remove from the tree.

The new documents already replace these files for: current status
(`pcc-nd100-technical-status.md`), the calling convention
(`nd100-calling-convention.md`), floating point (`nd100-floating-point.md`),
the history (`pcc-nd100-development-history.md`, `pcc-nd100-timeline.md`),
and open bugs (`pcc-nd100-open-items.md`).

## A. Files worth bringing back as current references (4)

| File | Verdict | Why | Correction needed first |
|------|---------|-----|-------------------------|
| `nd100-large-frames.md` | BRING BACK | Only description of the indirect B-relative far access (seven instruction sequences, the PTM=1 fence bug, the removal of `_ovf`); matches `arch/nd100/local2.c` | line 234 still lists `MIN_NNN 62` (removed `e69fec8`); "709 tests"; "~119 words" vs 113 |
| `test-creation-guide.md` | BRING BACK | The only how-to for adding tests; `.xfail` vs `.compile_fail` semantics; shell and terminal gotchas | count "137 as of 2026-03-07"; assembler path names the old fork and the binary `as` (it is `nd100-as`) |
| `nd100-installation-guide.md` | BRING BACK | The only description of `make install`, the driver pipeline and the two-pass build option | not re-verified against a current install |
| `nd100-assembler-fixes.md` | BRING BACK (renamed, e.g. `bug-fix-log.md`) | The per-fix root-cause record, Fix 1 (2026-02-13) to Fix #127 (2026-06-26); nothing else holds the STD/LDD, halving-trick, `offcon` byte-offset write-ups | title misleading (only Fixes 1-6 and 39 are assembler); gaps #62-#76, #81-#87, #91-#105, #107-#121 are in the work logs and commits; two "Fix #47" entries |

## B. Files that are history and should be kept unchanged (23)

| File | Verdict | Why keep | What is wrong or stale in it |
|------|---------|----------|------------------------------|
| `worklog-2026-03.md` | HISTORY | dated per-bug record 03-21 to 03-30 with commits; the NOT-A-PCC-BUG verdicts | -- |
| `worklog-2026-04.md` | HISTORY | the #094-#109 record incl. the `(int)charptr` decision and kernel-boot regression | three sections duplicated verbatim; #099/#102/#103 each used twice |
| `worklog-2026-05.md`, `worklog-2026-05-16.md`, `worklog-2026-05-23.md`, `worklog-2026-05-31.md` | HISTORY | #104-#114, re-entrant frames, AUTOINIT 96, ALCHAR 8, the kernel team's direct commit | -- |
| `worklog-2026-07-20.md` | HISTORY | only description of `dtofix()` besides the new FP note | -- |
| `nd100-pcc-project-story.md` | HISTORY | how the project started, cross-team numbering collision story, self-hosting and upstreaming plans | status section is April 2026; says the cast escape hatch exists (removed June) |
| `ai-chat.md` (+ `ai-chat-index.md`, new) | HISTORY | 50 team messages; only record of the linker archive bugs, the Bug 028/029/030 reversals, the echo/DAP investigation, Change #064 | not chronological; first-person session text; colliding numbers |
| `nd100-byte-challenges.md` | HISTORY | block-byte instruction formats; the pre-runtime calling-convention analysis; annotated hello of Feb 2026 | prologue and AUTOINIT shown are the skeleton's |
| `nd100-byte-pointer-strategy.md` | HISTORY | the 16-bit encoded byte pointer design that was never adopted; MMU analysis | recommends a direction not taken |
| `nd100-challenges-explained.md` | HISTORY | runtime-library plan; the L-register and packed-pair ideas | says csav/cret do not exist |
| `nd100-codegen-strategy.md` | HISTORY | the "emulate and post-process" strategy as first written; Feb 2026 cc2 statistics; Sethi-Ullman future section | fixed 62-word frame, counts of Feb 17 |
| `nd100-compiler-challenges.md` | HISTORY | the 2026-02-13 gap inventory (earliest dated status) | everything in the addendum since fixed |
| `nd100-implementation.md` | HISTORY | the three-layer goal vs reality; delay-rule description | "no peephole yet", "FP not attempted", 95 templates |
| `nd100-stack-frames.md` | HISTORY | ENTR/LEAVE comparison, L-register hardware tables and the decision not to use L | proposes an `_sp`-based csav never written; contradicts itself on overhead (6 vs 2 words); replaced by `nd100-calling-convention.md` |
| `bsd-libc-string-label-bug.md` | HISTORY | string emission mechanism; closed as not reproducible | root cause never confirmed |
| `HANDOFF-charstruct-copy.md` | HISTORY | bisect helper and the verification matrix for the open regression (matrix copied into `pcc-nd100-open-items.md`) | names AI tools and private rules |
| `pcc-bug-charstruct-copy-byte-offset-src-regression.md` | HISTORY (open bug) | the only record of the one regression recorded as open | none; still open as far as the record shows |
| `pcc-bug-115-register-char-spill-message.md` | HISTORY | only prose record of fixes 115A/B/C | the qsort question was never closed |
| `pcc-bug-117-charptr-preinc-assign.md`, `pcc-bug-118-comma-operator-eval-order.md`, `pcc-bug-119-comma-loop-hoist.md`, `pcc-bug-120-loop-index-hoist.md`, `pcc-bug-121-char-truncate.md` | HISTORY | root-cause analyses of five fixed bugs, with the loop-hoisting chain | #118's fix text is the first version (narrowed by `54f92ea`, #119) |
| `pcc-bug-128-charptr-array-postdec-store-drop.md`, `pcc-bug-130-double-to-long-16bit-dnz.md`, `pcc-bug-131-double-to-long-regression-dp-fnum.md` | HISTORY | the port's reports with assembly evidence and A/B bisection | all three still say "unfixed"; fixed in `7eceab7`, `e0fb42f`; #131's aliasing hypothesis was disproved |
| `nd100-floating-point-plan.md` | HISTORY | hardware format and instruction tables (now merged into `nd100-floating-point.md`) | body says "no FP templates exist"; superseded by `fe962f1` and `e0fb42f` |
| `bsd-kernel-frame-update-prompt.md` | HISTORY | the fixed-126-word convention values and the March syscall-stub prolog | superseded by Change #064 and AUTOINIT 96 |
| `pcc-optimize-plan.md` | HISTORY (unstarted plan) | measured redundant cc2 patterns; the only plan for cc2 improvement | none of its functions exist; cc2 line numbers stale |

## C. Files that can be deleted (31)

Each has nothing that is not in git history, in another `old/` file, or in
the new documents. Deleting them loses no information about the process
because the episode is summarised, with line citations, in
`pcc-nd100-development-history.md` section 15 and `pcc-nd100-timeline.md`.

| File | Why it can go | Where the content survives |
|------|---------------|----------------------------|
| `XFAIL-FIXES-README.md` | index of four siblings, all dated 2026-03-07 and superseded two days later; internal count conflicts | timeline section 2; inventory |
| `complete-xfail-fix-guide.md` | procedures for fixes that were done differently (ZR "not implemented" was wrong; test 144 fix landed in `cgram.y`, not `pftn.c`) | history section 15 items 5; `nd100-assembler-fixes.md` #44/#44B/#45 |
| `xfail-analysis-design-questions.md` | design questions answered by the work of 2026-03-08/09 | history section 12 |
| `xfail-fixes-progress.md` | same-day progress report, contradicted by its siblings on counts | `nd100-assembler-fixes.md` #45 |
| `test-implementation-summary-mar2026.md` | list of tests 126-145; the tests themselves are in `tests/nd100/` | test files |
| `LONG_INVESTIGATION_REPORT.md` | root-cause claim disproved by Fix #47/#48; template proposal abandoned | history section 15 item 5; `nd100-assembler-fixes.md` 1633-1777 |
| `LONG_IMPLEMENTATION_STATUS.md` | "70% complete" status of 2026-03-08, superseded next day; inconsistent counts | same |
| `LONG_SUPPORT_PLAN.md` | plan whose approach (explicit SOREG loads) was not used | same |
| `INVESTIGATION_FIX47.md` | the `p1negrel` debug findings are the one unique bit; the rest superseded | timeline 03-08 row cites its commits; keep only if the debug trace matters |
| `AUTONOMOUS_FIX_PLAN.md` | session plan; no evidence it was followed | -- |
| `nd100-loop-bug-analysis.md` | asserts indirect global loads fail; contradicted by the closing report | history section 15 item 4 |
| `nd100-fix-41-final.md` | says the only change was a build setting; arithmetic does not add up | same |
| `fix-42-ldd-bug.md` | superseded the same day by Fix #43 (`NEVER(RegD)`) | `nd100-assembler-fixes.md` 1260-1320 |
| `PROMPT-pcc-documentation-generator.md` | prompt superseded by `tools/pcc-docgen.c` three days later | the generator |
| `pcc-bug-115-indirect-call-not-pcc-message.md` | "not a PCC bug" relay; the `SYS.h` macro analysis belongs to the port | port repository; timeline 06-06 row |
| `pcc-bug-119-comma-loop-hoist-message.md`, `pcc-bug-120-loop-index-hoist-message.md`, `pcc-bug-121-char-truncate-message.md` | relays whose analysis twins are kept (B); the cast-ban notice and the `d[j+1]=d[j]` item are in `pcc-nd100-open-items.md` | the twins; open items |
| `pcc-bug-123-long-uminus-highword-message.md`, `pcc-bug-124-long-uminus-divisor-message.md`, `pcc-bug-126-nested-char-struct-odd-offset-message.md`, `pcc-bug-127-struct-copy-odd-offset-charstruct-message.md`, `pcc-bug-127-compact-loop-message.md` | relays; the analyses are `nd100-assembler-fixes.md` #123-#127 (the compact-loop rationale is at its lines 2740-2761) | fix log |

Counts: 4 bring back, 23 history, 31 delete = 58.

## D. What the value analysis does not decide

- Whether `old/` itself stays or becomes something like `history/`.
- Whether the 23 HISTORY files get a dated one-line note at the top (they are
  unchanged now).
- `arch/nd100/BUGS.md` (the `ninval()` report, fixed in `6026c3f`) was left in
  `arch/nd100/`; it is the only Markdown file in the source directory.
- `README.md` and the old project notes still show `~/repos/...` example paths in their
  command blocks.
