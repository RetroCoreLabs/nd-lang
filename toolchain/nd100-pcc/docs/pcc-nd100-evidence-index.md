# PCC ND-100 Backend: Evidence Index

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


This file lists every source of evidence used by `docs/pcc-nd100-timeline.md`,
`docs/pcc-nd100-development-history.md`, `docs/pcc-nd100-technical-status.md`
and `docs/documentation-inventory.md`, and says what each source can and
cannot prove. All paths are relative to the repository root unless the item
lives in another repository, in which case it is marked **external**.

Reading conventions:

- `<repo>:<path>` (for example `bsd211_481:tools/PCC-BUG-INDEX.md`) names a file in
  another repository checked out beside this one; such items are **external**.

- `<hash>` means `git show <hash>` in this repository.
- `file:line` means the line as of commit `2f48fd1` (branch `doc-update`,
  2026-09-18).
- "Reliability" states what the item is good for and where it is known to be
  wrong or contradicted.

---

## 1. Git history

| Item | What it proves | Reliability |
|------|----------------|-------------|
| `git log` (336 commits, 2026-02-12 to 2026-09-18, one author) | Order and dates of every change; commit messages contain fix numbers, test counts, and often the root cause. | Author dates only. Commit messages use three different bug-numbering systems (see section 6). Test counts in messages were not re-run. |
| Commits per month: Feb 23, Mar 179, Apr 48, May 52, Jun 20, Jul 11, Sep 3 | Intensity of work by period. | `git log --format='%ad' --date=format:'%Y-%m' \| sort \| uniq -c` |
| `1a066c6` "original version from ragge" | The starting point: 520 files, upstream PCC plus `arch/nd100/` and `arch/nd100.tgz`. | First commit; no earlier history exists in this repository. |
| `22d20a2` | The only merge commit ("Merge COLORMAP/OREQ/iostat fixes into main", 2026-03-15). | Proves a short-lived branch existed on that day; the branch itself is gone. |
| `git log --diff-filter=AD -- 'tests/nd100/*.xfail'` | Every XFAIL marker added or removed, with the commit that did it. | Complete for tracked markers. |
| `git log -G'define\s+AUTOINIT' -- arch/nd100/macdefs.h` | `AUTOINIT` values 0, 16, 32, 80, 96 and the commit for each. | Use `-G`, not `-S` (the string count never changed). |
| `git log -G'define\s+ALCHAR' -- arch/nd100/macdefs.h` | `ALCHAR` 8 (skeleton), 16 (`bbf1b82`), 8 (`5849ad3`). | Same caveat. |
| `git diff --stat 1a066c6 HEAD -- mip cc common configure.ac` | Which machine-independent files were touched (24 files, 473 insertions): `cgram.y`, `init.c`, `pftn.c`, `trees.c`, `cpp.c`, `softfloat.c/h`, `mip/match.c`, `mip/regs.c`, `mip/reader.c`, `mip/common.c`, `mip/manifest.h`, `mip/pass2.h`. | Shows the port was not confined to `arch/nd100/`. |
| `git log --merges`, `git tag`, `git branch -a` | No tags; branches `main` and `doc-update`; remote `origin/main`. | -- |

## 2. Skeleton and upstream provenance

| Item | What it proves | Reliability |
|------|----------------|-------------|
| `DATESTAMP` (`20231017`), `configure.ac:5` (`1.2.0.DEVEL`), `CVS/Root` (`pcc.ludd.ltu.se:/cvsroot`) | Upstream snapshot identity. | Direct. |
| `arch/CVS/Entries` has no `nd100` line; `arch/nd100/CVS` does not exist | The nd100 backend was not part of the CVS checkout. | Direct. |
| `arch/nd100.tgz` (`tar tvzf`: six files, owner `ragge/staff`, timestamps 2026-02-12 11:26-11:29) | The skeleton arrived as a tarball on 2026-02-12. | Byte-identical to `arch/nd100/*` at `1a066c6` (verified with `diff`). |
| `$Id$` lines at `git show 1a066c6:arch/nd100/{order.c,table.c,local2.c,code.c,local.c,macdefs.h}` line 1 | The skeleton's own revision history: 2021-11-21 to 2023-08-20, author `ragge`. | The CVS revisions themselves are not available here. |
| `git show 1a066c6:cc2/cc2.nd100.c` line 1 (`$Id: cc2.nova.c,v 1.2 2021/12/18`) | The peephole optimiser was cloned from the Nova one. | Direct. |
| `arch/nd100/README` (6 lines) | Ragge's only prose: class B pairs AD and TX, MSW at the lower address. | Direct. |
| `arch/nd100/{a.out,perm.awk.o,perm2.awk.250506,mkcol.awk,mktbl.awk,perm.c}` | Skeleton tooling and leftovers shipped with the tarball. | Not documented anywhere; purpose of `perm*.awk` is not stated. |

## 3. Source files (current state)

| Item | What it proves | Reliability |
|------|----------------|-------------|
| `arch/nd100/macdefs.h:39-101` | Type sizes (`SZCHAR 8`, `SZINT 16`, `SZLONG 32`, `SZFLOAT`=`SZDOUBLE` 48), `SZPOINT` 32 for `char *`, `ALCHAR 8`, `WORD_ADDRESSED`, `TARGET_BE`, `AUTOINIT 96`, `ARGINIT 32`. | Direct. |
| `arch/nd100/local2.c:104-116` | Frame formula `NNN = p2maxautooff + max(maxargsz, 8)`, minimum 14, `MIN_NNN=62` removed. | Direct (comment block and code at 244-284). |
| `arch/nd100/local2.c:270-284` | Prologue: `ldt [.word NNN]`, `copy sl da`, `jpl i [.word csav ]`, `.word NNN`, fence. | Direct. |
| `arch/nd100/local2.c:421` `twolcomp()`, `:577` `chpcomp()`, `:878` `dtofix()`, `:3031` `COLORMAP()`, `:160` `emit_b_op()`, `:149` `emit_add_imm()` | The named mechanisms exist today. | Direct. |
| `arch/nd100/local.c:1931` `classb_reduce()`, `:1833` `spill_to_temp()`, `:1692` `has_funccall()`, `:1794` `rhs_reads_lhs_base()`, `:1668` `is_nontrivial()`; Level 1-6 comments at 1961, 2024, 2080, 2156, 2253, 2300 | The pass-1 pressure reducer and its six levels. | Direct. |
| `arch/nd100/local.c:703` `warner(Wcharptr_cast)` | The char pointer cast diagnostic still exists. | Whether `-Wno-error=charptr-cast` still disables it was not checked. |
| `cc/ccom/cgram.y:1071-1075` `in_loop_cond` | The loop-condition flag used by fixes #114, #119, #120, #127. | Direct. |
| `arch/nd100/table.c` (2126 lines; 215 entries by `grep -c '^{ [A-Z]'`; 207 `@doc` annotations) | Template count. | The generated index says 215 templates. |
| `arch/nd100/local2.c` `zzzcode()` switch: 48 distinct `case` letters | Zzzcode count. | Matches `docs/pcc-nd100-backend/index.md:11`. |
| `cc2/cc2.nd100.c` (1022 lines; functions `readftn`, `movecon`, `renum`, `jmpdist`, `optfence`, `optinsfence`, `optload`, `optdead`, `printftn`) | The peephole passes that exist. | `optload_double`, `optcopy`, `optforward` from `pcc-optimize-plan.md` do not exist. |
| `lib/nd100/*.s` (17 files) with `git log --diff-filter=A` dates | Runtime helpers and when each appeared: crt0/csav/cret/`__lsh`/`__rsh`/`__ursh`/`cptr_add`/`cptr_sub` 02-14, `cptr_norm` 02-15, `__lmul` 03-08, `__ldiv`/`__lrem`/`__llsh`/`__lrsh`/`__lursh` 03-09, `fcret` 03-15, `cptr_diff` 03-19. | `lib/nd100/Makefile` lists only 10 of them and points at the assembler by absolute home path. |
| `lib/nd100/csav.s`, `cret.s`, `crt0.s` (comments) | The calling convention as implemented: `callee_B = old_B - caller_NNN - 3`, NNN in T, B-1..B-6 reserved. | Direct; the comment header in `csav.s` is the most current frame diagram in the repository. |
| `common/softfloat.h:139-148` (`NDFLOAT`) | The 48-bit ND float format in softfloat. | Direct. |
| `tools/pcc-docgen.c` (109 KB), `tools/build-pdf.sh`, `Makefile.in:46-55` | How `docs/pcc-nd100-backend/` is produced; hard-coded "Related Documentation" links at `pcc-docgen.c:1648-1651`; hard-coded `_ovf` prose at `:2702-2789`. | The generator's prose is hand-written and can be stale independently of the parsed tables. |

## 4. Tests

| Item | What it proves | Reliability |
|------|----------------|-------------|
| `tests/nd100/*.c` (842 files), `*.expected` (generated assembly), `*.rc` (403), `*.preprocess` (464), `*.linklibs` (82), `*.compile_fail` (7), `*.xfail` (0) | Suite size and shape; `.expected` files are on-disk evidence of what the compiler emitted at the last regeneration. | Whether every test passes today was not re-run for this reconstruction; last recorded run 842/842 (`docs/old/worklog-2026-07-20.md:59`). |
| `tests/nd100/run_tests.sh` | The three test levels and the tool paths it uses (`AS` default `$HOME/repos/norsk_data/nd100-as/nd100-as`). | -- |
| `tests/nd100/00_return_zero.expected`, `10_add.expected`, `85_char_ptr_arg.expected`, `350_fp_sub.expected`, `713_large_frame_reentrant.expected` | Representative generated code used as examples in the history report. | Current `.expected` content; regenerated at various dates. |
| Test numbers by first-commit date (100: 02-14; 150: 03-07; 200-250: 03-12; 350: 03-15; 400: 03-16; 450: 03-19; 500: 04-01; 550-600: 04-08; 700: 05-14; 750: 05-18; 800: 06-08; 847: 07-20) | Maps test-number ranges to periods. | `git log --diff-filter=A` per file. |
| `tests/nd100/370-389_*` | Reduced BSD userland reproducers (grep, crypt, uiomove, tty, sort, spline, df, od, fgrep, iostat). | Names only; the original programs are external. |
| `tests/nd100/menu_test.*` | The 530-line stress program (exit code 21). | -- |
| `tests/nd100/helpers/377_stubs.o`, `tests/nd100/qsort_lib.o` | Two object files are tracked in git. | Not documented. |

## 5. Documents in `docs/` (see `docs/documentation-inventory.md` for the full table)

Primary historical sources, in order of usefulness for the chronology:

| Document | Period covered | Reliability |
|----------|----------------|-------------|
| `docs/old/nd100-assembler-fixes.md` | Fix 1 (2026-02-13) to Fix #127 (2026-06-26) | Best per-fix root-cause record; numbering gaps (#62-#76, #81-#87, #91-#105, #107-#121 absent) and collisions (Fix #47 twice, 26/26c, 44/44B); two Fix #41 entries are one line each. |
| `docs/old/worklog-2026-03.md`, `-04.md`, `-05.md`, `-05-16.md`, `-05-23.md`, `-05-31.md`, `-07-20.md` | 2026-03-21 to 2026-07-20 | Dated, cite commits and test counts; the April log duplicates three sections and reuses #099/#102/#103 for different bugs. |
| `docs/ai-chat.md` | 2026-03-12 to 2026-03-26 | 50 messages between teams; only 8 carry dates; not in chronological order; contains first-person session text; bug numbers collide (#031, #032, #047, 029/030 vs #91). |
| `docs/old/nd100-pcc-project-story.md` | to 2026-04-09 | Narrative with war stories; status section stale after April. |
| `docs/pcc-bug-*.md` (19 files) | 2026-06-06 to 2026-07-20 | Per-bug analyses and relays; the pairing between analysis and relay is documented in the inventory. |
| `docs/HANDOFF-charstruct-copy.md`, `docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md` | 2026-06-26 | The one regression recorded as OPEN in this repository. |
| `docs/old/nd100-compiler-challenges.md:1272-1461` (addendum dated 2026-02-13) | State after the first day of testing | The earliest dated snapshot of what worked. |
| `docs/old/nd100-codegen-strategy.md`, `docs/old/nd100-implementation.md` | State around 2026-02-17 (121/122 tests, 39 fixes) | Accurate for that date; stale for frames, FP, peephole. |
| `docs/old/nd100-byte-pointer-strategy.md`, `docs/old/nd100-byte-challenges.md`, `docs/old/nd100-challenges-explained.md` | Before the runtime existed (say csav/cret "do not exist yet") | Design-option analyses; their recommended end state (16-bit encoded byte pointers) was not adopted. |
| `git:XFAIL-FIXES-README.md` and four companions; `docs/LONG_*`; `git:LONG_SUPPORT_PLAN.md`, `git:INVESTIGATION_FIX47.md`, `git:AUTONOMOUS_FIX_PLAN.md` (root) | 2026-03-07/08 | Plans and investigations from the two-day long-support effort; several of their root-cause statements were later disproved (see history report section 15). |
| `docs/old/nd100-large-frames.md`, `docs/old/nd100-stack-frames.md` | to 2026-05-24 | Large-frames doc is current apart from `MIN_NNN` and the test count; stack-frames doc mixes February proposals with May layout. |
| `docs/pcc-nd100-backend/*.md` (generated 2026-09-18) | Current templates, zzzcodes, functions | Parsed content is current; hand-written prose in `12-spill.md` still describes the removed static `_ovf` mechanism. |
| `README.md`, the old project notes | -- | README status figures date from 2026-03-19 (469 tests, 3 XFAIL, 64-word frame, 44 zzzcodes); the old project notes says 770 tests (2026-05-31). |

## 6. Bug and fix numbering systems (needed to read any of the above)

| System | Where used | Range seen | Notes |
|--------|-----------|------------|-------|
| Compiler "Fix N" | `docs/old/nd100-assembler-fixes.md`, commit messages until ~2026-03-14, the old project notes, private notes | 1 to 127 | Numbers 62-76, 81-87, 91-105, 107-121 have no entry in the fixes log; some appear only in commits (`1ac2931` "Fix #67", `06043b5` "Fix #79", `86429cf` "Fix #82, #83") or work logs. |
| Port-team "Bug #NNN" (kernel and userland kept separate sequences) | `docs/ai-chat.md`, `docs/worklog-*.md`, `docs/pcc-bug-*.md`, commit messages from 2026-03-15 | #013 to #131 | Collisions documented in the inventory: #031, #032, #047, #099, #100/#103, #102, #103, #115. The kernel's "Bug 030" was answered as "Bug #91". |
| Commit "fix #N" from 2026-05-24 | `93c07e5` onwards | #112 to #131 | Uses port numbers; the same number can mean different things in different places (e.g. #113 in `72d664d`, `docs/old/worklog-2026-05-16.md:13`, `ece7a9f`). |
| Change #064 | `f0e9964`, `docs/old/worklog-2026-03.md:93` | -- | The kernel team's change request numbering. |

## 7. External evidence (outside this repository, on this machine)

| Item | What it proves | Reliability |
|------|----------------|-------------|
| `bsd211_481:tools/` (92 `pcc-bug-*` files; `PCC-BUG-INDEX.md`, `PCC-BUG-STATUS.md` last audited 2026-05-13) | The port teams' original bug reports and their status tracking; 59 marked fixed as of 2026-05-13. | **external**; not inspected beyond the two index headers. |
| `bsd211_481:docs/PORT-STATUS.md` (updated 2026-06-12, committed 2026-07-03) | What the compiled system does: boots to a shell prompt, "119 userland programs compile cleanly", at least 8 programs run via fork/exec, 4100-operation fork/exec soak. | **external**; states the port's view, not re-verified here. |
| `norsk_data/nd100-as:` (binary `nd100-as`; `ASSEMBLER-FIXES.md`, `LITERAL-POOL-SKIP-BUG.md`, `pcc-bug-018-literal-distance.md`) | The assembler fork and its own fix log. | **external**. `README.md`, the old project notes and `docs/old/test-creation-guide.md` name the binary `as`; only `nd100-as` exists. |
| `nd100x:` (emulator, `docs/cpu_documentation.md`, `src/cpu/float.c`) | Cited by several docs for instruction semantics (LBYT, DNZ, addressing modes). | **external**. |
| `nd100-tools:nd100-libc/`, `nd100-ld/`, `nd100-dump/` | libc, linker, object dumper used by run-level tests. | **external**. |

## 8. Evidence that was looked for and not found

| Question | Result |
|----------|--------|
| Any run on physical ND-100 hardware | None. Every run-level statement cites `nd100x`. |
| Correspondence before 2026-02-12 or a statement of who requested the port | None in this repository. |
| The CVS history of the skeleton (2021-2023) | Only the `$Id$` lines. |
| A record of Fix numbers 62-76, 81-87, 91-105, 107-121 in the fixes log | Absent; partly recoverable from commit messages and work logs. |
| The port-team bug reports #013-#131 themselves | External (`bsd211_481:tools/`), not in this repository. |
| Whether the char-aligned struct copy regression (2026-06-26) was fixed later | No commit after 2026-06-26 mentions it; status unknown. |
| Whether `docs/pcc-optimize-plan.md` (cc2 improvements) was started | The functions it proposes do not exist in `cc2/cc2.nd100.c`. |
