# Documentation Cleanup Plan (proposal of 2026-09-18, NOT adopted)

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


> **Status:** the folder tree proposed below was executed and then rejected by
> Ronny on 2026-09-18. What is in force instead: the new documents sit at the
> top of `docs/`, every old hand-written document sits unchanged in
> `docs/old/` under its original name, and each old file is judged in
> `docs/old-docs-value-analysis.md` before it is either brought back, kept as
> history or deleted. The file-by-file analysis below (sections 2-5) is still
> the basis for that judgement; the destinations it names are void.

Original status line: PROPOSAL. Nothing in this plan has been executed. No file has been
moved, renamed, merged or deleted. Basis: `docs/documentation-inventory.md`
(every file classified) and `docs/pcc-nd100-evidence-index.md`.

Principles applied:

1. Archive rather than delete whenever a file holds unique information about
   the development process. Only two files are proposed for deletion.
2. Historical documents are moved unchanged; a short dated header is the only
   edit proposed for them, and even that is optional.
3. Authoritative documents get corrected in place.
4. Every move that breaks a link is listed with the exact edit needed.
5. All new paths stay relative to the repository root.

---

## 1. Proposed structure

```text
docs/
  README.md                         index of everything below (new)
  architecture/
    backend-reference/              <- pcc-nd100-backend/ (generated, unchanged name inside)
    large-frames.md                 <- nd100-large-frames.md (updated)
    calling-convention.md           new, short, from csav.s comments + 12-spill tables (optional)
    floating-point.md               new, from nd100-floating-point-plan.md hardware sections + dtofix (optional)
  development-history/
    development-history.md          <- pcc-nd100-development-history.md
    timeline.md                     <- pcc-nd100-timeline.md
    evidence-index.md               <- pcc-nd100-evidence-index.md
    project-story-2026-04.md        <- nd100-pcc-project-story.md
    bug-fix-log.md                  <- nd100-assembler-fixes.md (renamed, crosswalk prepended)
    worklogs/                       <- worklog-*.md (7 files, unchanged)
    design-analyses-2026-02/        <- the 7 February design documents (unchanged + dated header)
  status/
    technical-status.md             <- pcc-nd100-technical-status.md
    documentation-inventory.md      <- this inventory
  bugs/
    open/                           charstruct-copy regression; open-items list
    resolved/                       11 per-bug analyses/reports; string-label report; arch/nd100/BUGS.md
  guides/
    installation.md                 <- nd100-installation-guide.md
    test-creation.md                <- test-creation-guide.md (updated)
  plans/
    cc2-optimize-plan.md            <- pcc-optimize-plan.md (from root; status line added)
  archive/
    correspondence/                 ai-chat.md + generated message index
    messages/                       12 pcc-bug-*-message.md relays
    prompts/                        3 prompt files
    handoffs/                       HANDOFF-charstruct-copy.md
    investigations/
      xfail-2026-03/                5 files
      long-support-2026-03/         5 files (2 from docs, 3 from root)
      fix41-42-loops-2026-03/       3 files
    plans/                          nd100-floating-point-plan.md, git:AUTONOMOUS_FIX_PLAN.md
```

Deviations from the structure suggested in the request: `development-history/`
holds the fix log and work logs (they are the primary sources), `status/` is
added for the two living status documents, and `archive/investigations/` is
split by episode so that each cluster keeps its internal links working.

The generated directory keeps its file names (`01-pipeline.md` ...) because
`tools/pcc-docgen.c` writes them; only its parent directory changes, which is
a one-line edit in the generator (`outdir` at `tools/pcc-docgen.c:144`) plus
`tools/build-pdf.sh:17` and `Makefile.in:53-55`. If that edit is not wanted,
leave `docs/pcc-nd100-backend/` where it is and drop the `architecture/backend-reference/`
line; nothing else in the plan depends on it.

## 2. File-by-file actions

Action vocabulary: **retain** (move unchanged), **rename**, **update** (edit in
place), **merge into**, **archive** (move under `archive/`), **replace** (a new
authoritative document supersedes it; the old one is archived), **delete**
(after explicit approval only).

### 2.1 February design analyses (7 files) -> `docs/old/`

| File | Action | Header to prepend (proposed text) |
|------|--------|------------------------------------|
| `nd100-byte-challenges.md` | archive, retain unchanged | "Written 2026-02-16 before the runtime existed. Historical design analysis. Current byte-pointer facts: architecture/backend-reference/11-charptr.md." |
| `nd100-byte-pointer-strategy.md` | archive, retain unchanged | "Written 2026-02-16. Its recommended end state (Option B, 16-bit encoded byte pointers) was never implemented; the compiler kept 32-bit T:X pointers." |
| `nd100-challenges-explained.md` | archive, retain unchanged | "Written 2026-02-16. States that csav/cret do not exist; they were added 2026-02-14 in lib/nd100/. The L-register proposal was rejected (see nd100-stack-frames.md section 10)." |
| `nd100-codegen-strategy.md` | archive, retain unchanged | "Reflects the state of 2026-02-17 (fixed 62-word frame, 39 fixes, 122 tests). The register strategy it describes is still in use and is documented from source in architecture/backend-reference/14-regstrategy.md." |
| `nd100-compiler-challenges.md` | archive, retain unchanged | "Analysis of 2026-02-13/16 with a dated bug inventory; every item in the addendum has since been fixed or implemented." |
| `nd100-implementation.md` | archive, retain unchanged | "Snapshot of 2026-02-16 (121/122 tests, no peephole yet, no floating point). Superseded by the generated backend reference." |
| `nd100-stack-frames.md` | archive unchanged AND replace | Header: "Sections 1-6 were partly updated to the 2026-05-24 layout; sections 3, 7, 8-11 describe February proposals (an _sp-based csav that was never written) and the L-register decision." Replacement: a new `architecture/calling-convention.md` (see 3.1). |

Unique material preserved by keeping these files unchanged: block-byte
instruction formats, MMU/PT-APT analysis, L-register hardware tables, the
2026-02-13 gap inventory, February cc2 statistics, the Sethi-Ullman section.

### 2.2 Fix log, work logs, project story -> `docs/development-history/`

| File | Action | Edits |
|------|--------|-------|
| `nd100-assembler-fixes.md` | rename to `bug-fix-log.md`; update | Prepend: (a) a note that only Fixes 1-6 and 39 concern the assembler; (b) a numbering crosswalk (copy of evidence-index section 6); (c) a table "fixes recorded elsewhere" listing #62-#76, #81-#87, #91-#105, #107-#121 with the commit or work log that documents each. Do not edit existing entries. |
| `worklog-2026-03.md`, `-05.md`, `-05-16.md`, `-05-23.md`, `-05-31.md` | retain unchanged -> `worklogs/` | none |
| `worklog-2026-04.md` | retain -> `worklogs/`; optional update | remove the three verbatim duplicate sections (lines 438-462, 482-500, 741-746) or mark them "duplicate of section above" |
| `worklog-2026-07-20.md` | retain -> `worklogs/`; update | replace the 15 root-anchored paths with repo-relative ones (rule: no machine-specific paths in committed files) |
| `nd100-pcc-project-story.md` | rename to `project-story-2026-04.md`; update | change line 3 "living document" to "snapshot as of 2026-04-09"; add one line under section 6 pointing to `status/technical-status.md`; leave the rest |

### 2.3 Architecture and guides

| File | Action | Edits |
|------|--------|-------|
| `nd100-large-frames.md` -> `architecture/large-frames.md` | update | line 234: remove `MIN_NNN 62` (removed in `e69fec8`); line 252: "709 tests" -> "842 tests as of 2026-07-20"; line 11: reconcile "~119" with K = 113 at line 48 |
| `pcc-nd100-backend/` -> `architecture/backend-reference/` (optional) | retain; update generator | `tools/pcc-docgen.c:144` outdir; `:1648-1651` "Related Documentation" links; `:2702-2789` replace the static `_ovf` prose with the indirect B-relative description; then `make docs` (a build: Ronny's call) |
| `pcc-nd100-backend-reference.pdf` | delete from the tree after approval (see section 5); keep generating it | add `docs/**/pcc-nd100-backend-reference.pdf` to `.gitignore`; README says "built by make docs" |
| `nd100-installation-guide.md` -> `guides/installation.md` | retain; investigate | confirm the installed-file list against a current `make install` before relying on it (not done here) |
| `test-creation-guide.md` -> `guides/test-creation.md` | update | line 13 count -> current; line 623 assembler path -> the `nd100-as` binary via an environment variable (`AS`) as `tests/nd100/run_tests.sh` does; replace the 22 root-anchored paths; line 637 absolute link -> relative |

### 2.4 Bugs

`docs/bugs/open/`:

| File | Action |
|------|--------|
| `pcc-bug-charstruct-copy-byte-offset-src-regression.md` -> `bugs/open/charstruct-copy-source-byte-offset.md` | retain; add "Status as of 2026-09-18: no later commit addresses this; reproducer not re-run". Merge into it the verification matrix from `HANDOFF-charstruct-copy.md:118-130` and the two "what was tried" bullets (`:65-74`) if not already present (they are, in shorter form, at its lines 84-93; keep the fuller matrix). |
| new `bugs/open/README.md` | list the other recorded open items with their source lines: signed-char deref template (`pcc-bug-121-char-truncate.md:74-77`), variable-index struct copy (`pcc-bug-120-...-message.md:47-52`), odd-offset nested struct pointer (`pcc-bug-126-...-message.md:51-55`), `ulmod` provider (`arch/nd100/local.c:945-957`), qsort crash left open (`pcc-bug-115-register-char-spill-message.md:73-76`), cc2 plan not started. |

`docs/bugs/resolved/` (retain unchanged unless noted):

| File | New name | Edits |
|------|----------|-------|
| `pcc-bug-115-register-char-spill-message.md` | `bug-115abc-register-char-spill.md` | add "Fixed in 7545850, tests 780-782" at top |
| `pcc-bug-117-charptr-preinc-assign.md` | `bug-117-charptr-preinc-assign.md` | none |
| `pcc-bug-118-comma-operator-eval-order.md` | `bug-118-comma-operator-eval-order.md` | add two lines: fix narrowed in `54f92ea`; loop gating added by #119 (`942af31`) |
| `pcc-bug-119-comma-loop-hoist.md` | `bug-119-comma-loop-hoist.md` | none |
| `pcc-bug-120-loop-index-hoist.md` | `bug-120-loop-index-hoist.md` | none |
| `pcc-bug-121-char-truncate.md` | `bug-121-char-truncate.md` | none (its open item is indexed in bugs/open/README.md) |
| `pcc-bug-128-charptr-array-postdec-store-drop.md` | `bug-128-charptr-array-postdec-store-drop.md` | replace line 141 "unfixed" with "Fixed in 7eceab7 (2026-07-19), tests 843-846" |
| `pcc-bug-130-double-to-long-16bit-dnz.md` | `bug-130-double-to-long-16bit-dnz.md` | add "Fixed in e0fb42f (2026-07-20), test 847; see worklogs/worklog-2026-07-20.md" |
| `pcc-bug-131-double-to-long-regression-dp-fnum.md` | `bug-131-double-to-long-regression-dp-fnum.md` | add "Fixed in e0fb42f; the aliasing hypothesis (lines 93-98) was disproved, cause was inline constants (worklog-2026-07-20.md:75-94)" |
| `bsd-libc-string-label-bug.md` | `bug-string-label-loss-2026-03.md` | add "Closed as not reproducible 2026-03-12; root cause never confirmed" |
| `arch/nd100/BUGS.md` | `bug-ninval-initialized-data-2026-02.md` | add "Fixed in 6026c3f". Outside `docs/`: only if Ronny agrees to move it out of `arch/nd100/`. |

### 2.5 Archive

`docs/archive/correspondence/`:

| File | Action |
|------|--------|
| `ai-chat.md` | retain unchanged (its 52 root-anchored paths are quoted evidence; leave as is) |
| new `ai-chat-index.md` | table of the 50 messages: line range, to/from, subject, bug numbers, outcome (draft exists in the inventory work; ~60 lines) |

`docs/archive/messages/` (12 relays, retain unchanged except the two stray-line fixes):

`git:pcc-bug-115-indirect-call-not-pcc-message.md`, `git:pcc-bug-119-comma-loop-hoist-message.md`,
`git:pcc-bug-120-loop-index-hoist-message.md`, `git:pcc-bug-121-char-truncate-message.md`,
`git:pcc-bug-123-long-uminus-highword-message.md`, `git:pcc-bug-124-long-uminus-divisor-message.md`,
`git:pcc-bug-126-nested-char-struct-odd-offset-message.md` (strip lines 56-57 "EOF"/"echo done"),
`git:pcc-bug-127-struct-copy-odd-offset-charstruct-message.md` (strip lines 48-49),
`git:pcc-bug-127-compact-loop-message.md`, plus a `README.md` index (file, date, to, subject, outcome).

Before archiving `git:pcc-bug-120-loop-index-hoist-message.md`, its sections 2-3
(cast-error policy, variable-index struct copy) are already reflected in
`status/technical-status.md`; no further merge needed.

`docs/archive/prompts/`: `git:PROMPT-pcc-documentation-generator.md`,
`bsd-kernel-frame-update-prompt.md` (header: "Convention of 2026-03-12; csav
NNN handling changed again 2026-03-26 (Change #064) and AUTOINIT moved to
32/80/96"), `git:AUTONOMOUS_FIX_PLAN.md` (from root).

`docs/archive/handoffs/`: `HANDOFF-charstruct-copy.md` unchanged (after its
matrix is copied into the open-bug record).

`docs/archive/investigations/xfail-2026-03/`: `git:XFAIL-FIXES-README.md`,
`git:complete-xfail-fix-guide.md`, `git:xfail-analysis-design-questions.md`,
`git:xfail-fixes-progress.md`, `git:test-implementation-summary-mar2026.md`. Moved
together so their mutual references stay meaningful; their absolute
absolute home-directory links break in any case and are listed in section 4.

`docs/archive/investigations/long-support-2026-03/`: `git:LONG_INVESTIGATION_REPORT.md`,
`git:LONG_IMPLEMENTATION_STATUS.md`, and from the root `git:LONG_SUPPORT_PLAN.md`,
`git:INVESTIGATION_FIX47.md`. One-paragraph `README.md` stating the outcome
(Fix #47/#48, `561da87`, `2d88fc6`) and that the frontend theory was not the
shipped fix.

`docs/archive/investigations/fix41-42-loops-2026-03/`: `git:nd100-loop-bug-analysis.md`,
`git:nd100-fix-41-final.md`, `git:fix-42-ldd-bug.md`. `README.md` stating that the two
Fix #41 reports contradict each other and that Fix #43 superseded #42.

`docs/archive/plans/`: `nd100-floating-point-plan.md` (header: "Plan of
2026-03-15; all phases implemented by `fe962f1`, `8d81373`, `e0fb42f`; hardware
sections copied to architecture/floating-point.md if that file is created").

### 2.6 Plans and root-level files

| File | Action |
|------|--------|
| `pcc-optimize-plan.md` (root) -> `docs/old/pcc-optimize-plan.md` | retain; add status line "Not started as of 2026-09-18 (none of optload_double/optcopy/optforward exist in cc2/cc2.nd100.c); baseline count was 471" |
| `loop_test3_minimal` (root) | delete after approval (see section 5) |
| `README.md` | update: documentation section rewritten to the new structure; figures corrected (see inventory row); assembler binary name |
| the old project notes | update: `docs/test-creation-guide.md` -> `docs/old/test-creation-guide.md`; PDF path; "16 Markdown documents" -> 15; bug-fix policy -> `docs/old/nd100-assembler-fixes.md`; assembler binary name; test count |

### 2.7 The six new documents from this analysis

| File | Destination |
|------|-------------|
| `docs/documentation-inventory.md` | `docs/documentation-inventory.md` |
| `docs/documentation-cleanup-plan.md` | `docs/documentation-cleanup-plan.md` (or delete after execution) |
| `docs/pcc-nd100-evidence-index.md` | `docs/pcc-nd100-evidence-index.md` |
| `docs/pcc-nd100-timeline.md` | `docs/pcc-nd100-timeline.md` |
| `docs/pcc-nd100-development-history.md` | `docs/pcc-nd100-development-history.md` |
| `docs/pcc-nd100-technical-status.md` | `docs/pcc-nd100-technical-status.md` |

Their internal cross-references use the current `docs/<file>` names and would
need the same relative-path edit as everything else (section 4).

## 3. Proposed merges

### 3.1 New `architecture/calling-convention.md` (replaces `nd100-stack-frames.md` as the current reference)

Sources and what to take from each:

| Source | Take | Drop |
|--------|------|------|
| `lib/nd100/csav.s` header comment | the frame diagram B+N..B-(NNN+1), the `callee_B` formula, register clobbers | -- |
| `docs/pcc-nd100-backend/12-spill.md:11-136` | the step tables for prologue, csav, cret | the `_ovf` prose (stale) |
| `docs/nd100-stack-frames.md:42-128` | hardware ENTR/LEAVE comparison and why it is not used | sections 7 (proposed `_sp` csav), 3 (three-instruction prologue), the hello walkthrough |
| `docs/nd100-large-frames.md:206-214` | the NNN-in-T and 32767 statement | -- |
| `arch/nd100/local2.c:104-116` | the NNN formula and the 8-word helper area | -- |

Conflicts to resolve while merging: `nd100-stack-frames.md:103` ("6 words
overhead") versus `:119` ("2 words") -- the correct figure today is 6 reserved
words below B plus 2 words above (`macdefs.h:100`, `csav.s`); `12-spill.md:123`
("B-2 overlay slot") is wrong, `_ovno` is at B-6.

### 3.2 New `architecture/floating-point.md` (optional)

| Source | Take |
|--------|------|
| `docs/nd100-floating-point-plan.md:20-112` | format, registers, instruction table, NLZ/DNZ scaling |
| `docs/worklog-2026-07-20.md:14-51,75-107` | `dtofix()` decomposition and the constant-placement rule |
| `docs/pcc-nd100-backend/04-templates.md` FP sections | template names for cross-reference |
| `8d81373` commit message | the one-CLASSC-triple limitation and the TEMP extraction rule |

Drop: the plan's phases and open questions (answered by the code).

### 3.3 `bug-fix-log.md` crosswalk (prepended, not merged)

Content: evidence-index section 6 plus a table mapping absent fix numbers to
commits: #62 `496f1db`, #63 `e25efe2`, #64-#66 `37c9c9d`, #67 `1ac2931`,
#68 `17883f4`/`292130f`, #69 `6947023`, #70 `7052ed8`, #74 `a7b0dea`, #75 `825dea5`,
#76 `d78bc01`, #81 `9aecd81`, #82/#83 `86429cf`, #84 `346eb19`, #91 `e28018a`,
#92/#93 `3998d72`, #94 `800c29b`, #95 `d99fb26`, #96 `abcdf8f`, #97 `97bc22c`,
#98 `675b73f`, #100 `0e09b31`, #101 `13dd6f8`, #102 `366352b`/`3f13346`,
#104 `011d1e6`, #105 `570eb89`, #107 `c9b1b40`, #108 `b430e59`, #109 `31e326e`/`7f0e426`,
#110 `3aaf797`, #111 `900ff05`, #112 `93c07e5`, #113 `ece7a9f`, #114 `e69fec8`,
#115/#116 `7545850`, #117/#118 `f22d799`, #119 `942af31`, #120 `bf9b27e`,
#121 `267fb62`. (Numbers as used in the respective commit or work log; the
collisions are noted in the crosswalk.)

### 3.4 Not merged on purpose

The February design analyses overlap heavily with each other, but merging them
would destroy the record of which options were considered when. They are kept
whole.

## 4. Link and reference updates required

### 4.1 Links from code, build files and project files

| File:line | Current target | Change to |
|-----------|----------------|-----------|
| `README.md:208-244` | `docs/pcc-nd100-backend/*.md`, PDF | `docs/architecture/backend-reference/*.md` (only if the generated dir moves); PDF line -> "built by make docs" |
| `README.md:254-262` | 9 hand-written docs | new paths per section 2; five of the nine become archived and should be listed under "Historical design documents" |
| the old project notes:48` | PDF path | new path or remove |
| the old project notes:125` | `docs/pcc-nd100-backend/` "16 Markdown documents" | new path, "15" |
| the old project notes:173` | `docs/test-creation-guide.md` | `docs/old/test-creation-guide.md` |
| `Makefile.in:53-55` | `docs/pcc-nd100-backend/...` | new generated dir (if moved) |
| `tools/build-pdf.sh:17` | `OUTDIR="docs/pcc-nd100-backend"` | new generated dir (if moved) |
| `tools/pcc-docgen.c:144` | `outdir` default | new generated dir (if moved) |
| `tools/pcc-docgen.c:1648-1651` | `../nd100-codegen-strategy.md`, `../nd100-implementation.md`, `../nd100-assembler-fixes.md`, `../test-creation-guide.md` | `../../old/nd100-codegen-strategy.md` (or drop), drop implementation notes (superseded), `../../development-history/bug-fix-log.md`, `../../guides/test-creation.md` |
| `git:INVESTIGATION_FIX47.md:189` | `docs/nd100-assembler-fixes.md` | `../../../development-history/bug-fix-log.md` (file itself moves to archive) |

### 4.2 Links between documents (relative)

| File:line | Target | After the move |
|-----------|--------|----------------|
| `docs/nd100-stack-frames.md:659` | absolute `docs/nd100-challenges-explained.md` | same directory: `nd100-challenges-explained.md` |
| `docs/nd100-stack-frames.md` (large-frames reference) | `nd100-large-frames.md` | `../../architecture/large-frames.md` |
| `docs/worklog-2026-05-23.md` | `nd100-stack-frames.md`, `nd100-large-frames.md`, `12-spill.md` (bare names) | leave (bare names, not links) or annotate |
| `docs/worklog-2026-07-20.md:8,69` | absolute paths to `pcc-bug-130/131` | `../../bugs/resolved/bug-130-...md`, `bug-131-...md` |
| `docs/worklog-2026-03.md` | `ai-chat.md` (bare name) | leave or `../../archive/correspondence/ai-chat.md` |
| `docs/HANDOFF-charstruct-copy.md:24,141-142` | regression report, fix log, messages | `../../bugs/open/charstruct-copy-source-byte-offset.md`, `../../development-history/bug-fix-log.md`, `../messages/` |
| `docs/XFAIL-FIXES-README.md:16,23,31,39,143-147,221,285` | absolute paths to the four siblings and the test guide | siblings: bare names in the same folder; test guide: `../../../guides/test-creation.md` |
| `docs/complete-xfail-fix-guide.md:459-460` | absolute paths | `../../../guides/test-creation.md`, `git:xfail-fixes-progress.md` |
| `docs/xfail-fixes-progress.md:163` | absolute path | `../../../guides/test-creation.md` |
| `docs/test-creation-guide.md:637` | absolute path to the fix log | `../development-history/bug-fix-log.md` |
| `docs/LONG_INVESTIGATION_REPORT.md:147-148` | root `git:LONG_SUPPORT_PLAN.md`, self | same folder after the move |
| `docs/nd100-pcc-project-story.md:105,461-462,508` | `docs/worklog-2026-*.md` | `worklogs/worklog-2026-*.md` |
| the six new documents | `docs/<name>.md` cross-references | relative names per section 2.7 |

### 4.3 References that are already broken and stay broken (no action, note only)

`KNOWN-ISSUES.md`, `bug-index.md` (proposed in the project story, never
created); `MEMORY.md` (private notes); `cpu_documentation.md`,
`LITERAL-POOL-SKIP-BUG.md`, `pcc-bug-099-RESPONSE.md`, `pcc-bug-043/044/045-*.md`,
`pcc-bugs-037-040-current.md`, `pcc-open-bugs-2026-03-16-final.md`,
`pcc-bug-sh_word-colormap-regression.md`, `nd100ld-bug-single-pass-archive.md`,
`docs/pcc-bugs/025/029/030-*.md` (external repositories). The archive
`README.md` files should say so once.

### 4.4 Root-anchored paths (policy violation, separate from links)

17 files under `docs/` contain absolute home-directory paths. Proposal:
fix them only in documents that stay authoritative (`test-creation-guide.md`,
`worklog-2026-07-20.md`, the six new documents if any slipped in); leave
archived documents as they are, since editing quoted evidence has no benefit.

## 5. Deletion candidates (each requires explicit approval)

| File | Justification | What is lost | Alternative |
|------|---------------|--------------|-------------|
| `loop_test3_minimal` (repository root, 411 lines) | A copy of `tests/nd100/run_tests.sh` committed under a test's name on 2026-03-07 (`f046c56`); it is a shell script, not a test, and differs from the current runner. No file references it. | Nothing: the real test is `tests/nd100/loop_test3_minimal.c`; the old runner is in git history. | Move to `docs/archive/investigations/fix41-42-loops-2026-03/run_tests-2026-03-07.sh` |
| `docs/pcc-nd100-backend/pcc-nd100-backend-reference.pdf` (tracked 1.3 MB binary, 21 versions, ~21 MB of the 40 MB `.git`) | Fully derived by `make docs`; every regeneration adds 1.3 MB to history. | Nothing recoverable from the tree; history keeps old versions. | Keep tracking it and accept growth; or publish it as a release asset |
| `git:AUTONOMOUS_FIX_PLAN.md` (root) | A session plan whose content is entirely covered by `git:INVESTIGATION_FIX47.md` and `docs/LONG_IMPLEMENTATION_STATUS.md`; no evidence its steps were executed. | The record that an unattended debugging session was planned on 2026-03-08. | Archive under `archive/prompts/` (the default proposal above) |

No other file is proposed for deletion. In particular the 12 relay messages,
the two prompts, the handoff and the correspondence log are proposed for
archiving because each contains at least one statement found nowhere else
(listed in the inventory's "Unique information" column).

## 6. Edits that touch code or builds (flagged, not part of the documentation move)

1. `tools/pcc-docgen.c:2702-2789`: replace the static `_ovf` prose.
2. `tools/pcc-docgen.c:144`, `:1648-1651`; `tools/build-pdf.sh:17`; `Makefile.in:53-55`: paths, only if the generated directory moves.
3. `make docs` to regenerate after 1 and 2.
4. `.gitignore`: the PDF, if its removal is approved.
5. `lib/nd100/Makefile`: not a documentation matter, but it hard-codes `$(HOME)/repos/norsk_data/nd100-as/nd100-as` and lists 10 of 17 sources; noted for a separate decision.

## 7. Execution order (after approval)

1. Create the directories.
2. `git mv` every file per section 2 (one commit per group so the history stays readable; `git mv` preserves blame).
3. Apply the header notes and the small in-place updates (section 2.2-2.4).
4. Apply the link edits (section 4.1-4.2).
5. Create the four small index/README files (docs/README.md, bugs/open/README.md, archive/messages/README.md, archive/correspondence/ai-chat-index.md).
6. Optionally write the two merged architecture documents (section 3.1-3.2).
7. Update README.md and the old project notes.
8. Deletions, if approved, as a separate commit.
9. Generator edits and `make docs`, if approved, as a separate commit.

## 8. Open decisions for Ronny

1. Move the generated directory or leave `docs/pcc-nd100-backend/` in place?
2. Stop tracking the PDF?
3. Write the two merged architecture documents now, or only move files?
4. Move `arch/nd100/BUGS.md` out of the source directory?
5. Delete `loop_test3_minimal`, and delete or archive `git:AUTONOMOUS_FIX_PLAN.md`?
6. Fix root-anchored paths in archived documents, or leave quoted evidence untouched?
