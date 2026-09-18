# Value analysis of the documents in `docs/old/`

Purpose: a verdict per file. `docs/old/` held the 54 hand-written documents
that were at the top of `docs/` plus the four working notes that were at the
repository root, all unchanged; on 2026-09-18 the 23 files judged superseded
(XFAIL and long-support investigations of March, the Fix #41/#42 reports, two
prompts, nine relay messages) were deleted in commit `817b7a2` and 35 remain. Full per-file evidence (dates, accuracy checks
with line numbers, references) is in `documentation-inventory.md`; this file
only carries the verdict and the reason.

Three verdicts are used:

- **BRING BACK**: still correct and useful as a current reference; move to
  the top of `docs/` (with the small correction named).
- **HISTORY**: unique evidence of how the port was made, but not a current
  reference; keep in `old/` (or a folder Ronny chooses) and never edit.
- **DELETE**: nothing in it that is not in git history, in another file, or
  in the new documents; removed from the tree (done, commit `817b7a2`).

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

## D. What the value analysis does not decide

- Whether `old/` itself stays or becomes something like `history/`.
- Whether the 23 HISTORY files get a dated one-line note at the top (they are
  unchanged now).
- `arch/nd100/BUGS.md` (the `ninval()` report, fixed in `6026c3f`) was left in
  `arch/nd100/`; it is the only Markdown file in the source directory.
- `README.md` and the old project notes still show `~/repos/...` example paths in their
  command blocks.
