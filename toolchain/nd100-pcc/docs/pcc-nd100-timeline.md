# PCC ND-100 Backend: Evidence-Based Timeline

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


Companion to `docs/pcc-nd100-development-history.md` (the narrative report) and
`docs/pcc-nd100-evidence-index.md` (where every cited item lives).

How to read this file:

- Every dated row cites its evidence: a commit hash (`git show <hash>`), a
  document with line numbers, a test file, or a source location.
- **[F]** = verified fact read directly from git, source, or a file on disk.
- **[I]** = interpretation supported by the cited evidence but not stated
  outright anywhere.
- **[U]** = uncertain; the evidence is incomplete or the sources disagree.
- **[M]** = missing; no evidence found in this repository.
- Dates are commit author dates (`git log --date=short`) unless a document
  states its own date. Documents are cited as `docs/<file>:<line>`.
- Test counts are the numbers written in commit messages or work logs at
  that time; they were not re-run for this reconstruction.

All paths are relative to the repository root.

---

## 0. Before the repository (upstream and skeleton)

| When | Event | Evidence | Status |
|------|-------|----------|--------|
| 2021-11-21 to 2023-08-20 | The six skeleton backend files carry CVS `$Id$` revisions by `ragge`: `order.c` v1.9 (2021-11-21), `table.c` v1.10 (2022-01-11), `local2.c` v1.22 (2022-12-04), `code.c` v1.16 (2023-08-12), `local.c` v1.23 (2023-08-12), `macdefs.h` v1.20 (2023-08-20). | `git show 1a066c6:arch/nd100/<file>` line 1 of each file | [F] |
| 2021-12-18 | The skeleton peephole optimiser `cc2/cc2.nd100.c` carries the `$Id$` of `cc2.nova.c` v1.2, i.e. it was cloned from the Nova one. | `git show 1a066c6:cc2/cc2.nd100.c` line 1 | [F] |
| 2023-10-17 | Upstream PCC snapshot date (`DATESTAMP`), version `1.2.0.DEVEL` (`configure.ac:5`), CVS root `pcc.ludd.ltu.se:/cvsroot` (`CVS/Root`). | `DATESTAMP`, `configure.ac`, `CVS/Root` | [F] |
| unknown | The nd100 directory is not listed in `arch/CVS/Entries` and has no `CVS/` subdirectory, unlike every other `arch/*` directory. | `arch/CVS/Entries`, `ls arch/nd100` | [F] |
| 2026-02-12 11:26 to 11:29 | `arch/nd100.tgz` (owner `ragge/staff`) contains the six backend files; they are byte-identical to `arch/nd100/*` in the first commit. | `tar tvzf arch/nd100.tgz`; `diff` against `git show 1a066c6:...` | [F] |
| -- | Interpretation: Anders Magnusson developed the ND-100 skeleton in his own tree between 2021 and 2023 and handed it over as a tarball on 2026-02-12, outside the CVS import. | the rows above | [I] |
| -- | Who asked for the port, and any pre-2026-02-12 correspondence. | none in this repository | [M] |

**Skeleton state at import [F]** (`git show 1a066c6:...`):

| Item | Value |
|------|-------|
| `arch/nd100/table.c` | 680 lines, 94 template entries |
| `arch/nd100/local2.c` | 886 lines, 19 zzzcode letters, `twolcomp()` and `COLORMAP()` already present |
| `arch/nd100/local.c` / `code.c` / `order.c` / `macdefs.h` | 470 / 331 / 161 / 182 lines |
| Prologue | `copy sl da; jpl i [.word csav ]; .word NNN` with `NNN = p2maxautooff + maxargsz` (`local2.c:48-62`) |
| `AUTOINIT` / `ARGINIT` / `ALCHAR` | 0 / 32 / 8 |
| `SZPOINT` | 32 bits for `char *`, 16 for every other pointer (`macdefs.h:48`) |
| `SZFLOAT` = `SZDOUBLE` | 48 |
| `cc2/cc2.nd100.c` | 533 lines |
| `tests/`, `lib/`, `docs/` | absent |

---

## 1. Bring-up: 2026-02-12 to 2026-02-19 (23 commits)

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 02-12 | Import "original version from ragge" (520 files). | `1a066c6` | [F] |
| 02-13 | Assembler bugs Fixes 1-6 found (double free in `delay_reload()`, SEGV in `relocate()`, SKP operand parsing, SAA range, missing `rexo`, missing `cm2`). | `docs/old/nd100-assembler-fixes.md:10,18-259` | [F] |
| 02-13 | Compiler-challenges addendum records 110 tests passing at compile/assemble level and 10 validation tests at run level; struct args and struct return marked XFAIL; char locals "worked around, NOT FIXED". | `docs/old/nd100-compiler-challenges.md:1272-1461` | [F] |
| 02-14 | Fixed 62-word frame (`NNN=62`) to stop caller/callee frame mismatch corrupting arguments; templates for DIV/MOD/shifts/comparisons/globals/long add-sub; runtime library `lib/nd100/` created (crt0, csav, cret, cptr_sub, `__lsh`, `__rsh`, `__ursh`); 112-test suite (110 pass, 2 XFAIL); the old project notes and `docs/old/nd100-assembler-fixes.md` created. | `4e172a0`; `docs/old/nd100-assembler-fixes.md:344-398` | [F] |
| 02-14 | `ALCHAR` changed 8 to 16 (char locals occupy a full word). | `bbf1b82`; `git show bbf1b82:arch/nd100/macdefs.h` | [F] |
| 02-15 | HALT instruction added to emulator and assembler so `crt0` can stop the CPU. | `9202e40`; fixes doc `:526-579` | [F] |
| 02-15 | Byte stores (SBYT selection), char array base address, unary minus carry bug, stack moved out of shadow memory (`crt0` B=0xFE00). | `2019269`; fixes doc `:583-735` | [F] |
| 02-15 | Struct-by-value arguments (`strip_starg()`, ZO). Test 75 XFAIL removed. | `4d5cdf4`; fixes doc `:739-817` | [F] |
| 02-15 | Run-level tests now link with `nd100-ld` instead of concatenating files. | `3013955` | [F] |
| 02-15 | `notoff()` restricted to B/X/TX bases; global `char *` loads (Fix #29, #30). | `f1c6bf8`; fixes doc `:821-898` | [F] |
| 02-15 | Branch relaxation: all jumps become `jmp i [.word L]`, literal fences added; functions of 350+ instructions compile. Commit message notes itoa/strmanip fail "due to register pressure". | `05310aa`; fixes doc `:902-1001` | [F] |
| 02-15 | RMPY multiply template, char pointer EQ/NE, `setbin()` MINUS rewrite (Fixes #32-#34). | `1f3b57c` | [F] |
| 02-16 | `cptr_add`/`cptr_sub` `T*2` overflow fixed (Fix #35), Zv comparison zzzcode, test runner `printf` fix (dash `echo` corrupted `\0`). | `0bd634b`; fixes doc `:1048-1082` | [F] |
| 02-16 | `docs/old/nd100-codegen-strategy.md` committed. | `861f2fc` | [F] |
| 02-16 | cc2 peephole passes `optfence`/`optload`/`optdead` (332 assembly lines saved, 2.4%), `setorder()` CLASSB-first heuristic, menu_test stress test, and "6 architecture reference documents" committed: byte-challenges, byte-pointer-strategy, challenges-explained, compiler-challenges, implementation, stack-frames. | `341e40e`; `git log --diff-filter=A -- docs` | [F] |
| 02-16 | README added; toolchain paths switched to `nd100-tools` and the RonnyA assembler fork; `make tests` target. | `0b22a77`, `fe66925`, `6dcb69c` | [F] |
| 02-16 | Assembler Fix #39 (realloc size, string-table offset) found with menu_test (2651 lines of assembly, 1256 symbols). | fixes doc `:1141-1192` | [F] |
| 02-17 | Struct return by value via hidden first argument (Fix #40): last XFAIL cleared, 122/122 pass. | `d5b5f0c`; fixes doc `:1196-1246`; `5f161d5` README | [F] |
| 02-19 | `ninval()` stub returned 1 without printing, so every initialised global lost its data; fixed, and `arch/nd100/BUGS.md` written to document it. | `6026c3f`; `arch/nd100/BUGS.md` | [F] |
| 02-19 | Loop diagnostic tests and `docs/nd100-loop-bug-analysis.md` added; nested-loop test. | `d575700`, `5adb447` | [F] |
| 02-19 to 03-07 | No commits for 16 days. | `git log` | [F] |

---

## 2. Loops, XFAIL campaign and long support: 2026-03-07 to 2026-03-11

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 03-07 | Fix #41: loop/global-variable bug isolated with `loop_test3_minimal`; final analysis says the indirect addressing "was correct all along" and the only change was excluding cxxcom from the build. 132/133 pass. | `f046c56`..`7a4b1f4`; `docs/nd100-fix-41-final.md:5-69` | [F] |
| 03-07 | The two Fix #41 documents disagree on which loop test fails (`loop-bug-analysis` says loop_test3 FAIL / loop_test4 PASS; `fix-41-final` says the opposite). | `docs/nd100-loop-bug-analysis.md:21-28`; `docs/nd100-fix-41-final.md:23,34` | [F] |
| 03-07 | Fix #42 (`optldd` peephole for `ldd` vs `lda`) superseded the same day by Fix #43 `NEVER(RegD)`, described in the commit as "other LLM's suggested fix"; `optldd` removed. | `c0cd3ff`, `fe961e0`, `c51531b`, `f93d180`; fixes doc `:1260-1320` | [F] |
| 03-07 | Test-creation guide; 20 edge-case tests 126-145 with 5 XFAIL markers; five XFAIL planning documents committed in one commit. | `3fcac5b`, `0365da8` | [F] |
| 03-07 | Fix #44B (K&R struct params), Fix #44 (comparison with constants), Fix #45 (pointer ULT/ULE/UGT/UGE), long-comparison "research" (#46). 157/162. | `ca3bea1`, `41aa9ca`, `1cbaa0f`, `3731f51`; fixes doc `:1323-1568` | [F] |
| 03-08 | Long (32-bit) support day: 20 commits. NE-transformation investigation (`b9585b9`, `8fa45a4`), `oconvert()` workaround (`3a4f0ae`, `16e2e1c`), `__lmul.s` (`f8385c0`), SBREG templates WIP, then Fix #47 ordered comparisons with `twolcomp()` rewritten MSW-first (`561da87`). Three planning/investigation files were left at the repository root (`git:LONG_SUPPORT_PLAN.md`, `git:INVESTIGATION_FIX47.md`, `git:AUTONOMOUS_FIX_PLAN.md`) and two in `docs/`. | `git log --since=2026-03-08 --until=2026-03-09`; `git:LONG_INVESTIGATION_REPORT.md`; `git:LONG_IMPLEMENTATION_STATUS.md` | [F] |
| 03-08 | The long-support documents disagree on the template approach (SBREG constraints vs explicit SOREG loads), on the template count (18 vs 10), and on whether EQ was affected. | `git:LONG_IMPLEMENTATION_STATUS.md:26-30,100`; `git:LONG_INVESTIGATION_REPORT.md:57,71-72`; `git:LONG_SUPPORT_PLAN.md:12-13` | [F] |
| 03-08 | Installation guide written. | `062f177` | [F] |
| 03-09 | Fix #48: long EQ/NE, `__lmul.s` rewrite, `rmove()` for pairs; RMPY emulator bugs found; the `trees.c` NE-to-EQ hack from Fix #47 removed. All 5 long XFAILs cleared: 168/168. | `2d88fc6`; fixes doc `:1717-1777` | [F] |
| 03-09 | Code restyled to BSD KNF. BSD kernel support Fixes #49-54 (long shifts + SAD, char global stores, STASG+SNAME, `adrput` NAME+LONG, OREG base T/A, `__ldiv`/`__lrem`). Fix #55 PCONV int-to-struct-pointer, Fix #56 invalid `aad`. | `39173b8`, `df5fd57`, `31b3a36`, `a30e77d`; fixes doc `:1781-1975` | [F] |
| 03-10 | Fix #57 (long constant into TX), Fix #58 (STD/LDD are double-word: helpers rewritten), #59 (`clocal()` extracts MOD/DIV near char pointers, first "COLORMAP" pressure fix), #60 (RDIV halving trick), #61, #62, #63. | `18d2307`, `e173d43`, `bb87410`, `abb856e`, `496f1db`, `e25efe2`; fixes doc `:1978-2189` | [F] |
| 03-11 | Fixes #64-#69: null char pointer init, large-frame COLORMAP, `,a N`/`,t N` addressing rejected, `(char *)0` argument. Assembler binary renamed. | `37c9c9d`, `a81d968`, `292130f`, `6947023`, `8a66b46` | [F] |

---

## 3. Register pressure, frames, floating point, BSD userland: 2026-03-12 to 2026-03-31

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 03-12 | `classb_reduce()` added to `clocal()`: automatic extraction of sub-expressions when two CLASSB pairs would be needed (Fix #67, #68); 60 char pointer tests. | `1ac2931`, `17883f4` | [F] |
| 03-12 | Variable frame convention: `NNN = max(locals+args, 62)`, capped 127; `AUTOINIT` 0 to 16 (B-1 holds NNN); csav reads caller NNN from `[B-1]`; `crt0` stores NNN=0. Frame first raised to 126 words the same day (`d179d44`). | `1c53ebb`, `d179d44`; `docs/bsd-kernel-frame-update-prompt.md` | [F] |
| 03-12 | Static overflow spill (`_ovf` in `.bss`) for frames over 127 words, self-recursion rejected; Fix #79 OREG base A/T to X. | `06043b5` | [F] |
| 03-12 | Char initialisers emitted as `.word` (Fix #75); char pointer array type corruption (Fix #76); Fix #77 2-D char COLORMAP; Fix #78 long-to-char. | `825dea5`, `d78bc01`, `1c53ebb` | [F] |
| 03-12 | String-label loss bug report marked RESOLVED (cannot reproduce). | `eb7115b`; `docs/bsd-libc-string-label-bug.md:3` | [F] |
| 03-13 | Fix #81: `notoff()` accepts far B-relative OREGs (spill path dead code). "return value required" downgraded to warning. | `9aecd81`, `a8907bd` | [F] |
| 03-14 | Fix #82 (spill timing computed in `myreader()`), Fix #83 (STASG SNAME/SAREG). `install-symlinks` target. | `86429cf`, `57b2736` | [F] |
| 03-15 | Hardware floating point implemented (48-bit FPP: `fad/fsb/fmu/fdv/ldf/stf/nlz/dnz`; NDFLOAT softfloat format; `fcret.s`). 355 tests. | `fe962f1`; `common/softfloat.h:139-148`; `lib/nd100/fcret.s` | [F] |
| 03-15 | Port-team bug numbers appear in commit messages ("bugs 013-016", "Fix #017", "Bug 019", "kernel bugs 017-018"); a second numbering system now runs alongside the compiler's own fix numbers. | `a012316`, `6fd6cdd`, `2b01d23`, `d006e52` | [F] |
| 03-15 | Fifteen COLORMAP commits for BSD programs (grep, od, df, fgrep, crypt, tty.c, uiomove); `classb_reduce` Levels 5 and 6; `MAXLOOP` increase reverted after "bad sed edit"; failed sort/spline attempts cleaned up; the only merge commit in the history. | `4fcd294`, `997f783`, `14312a3`, `a75d303`, `61ef80d`, `22d20a2` | [F] |
| 03-15 | Six XFAIL regression tests for the remaining BSD failures (384-389). | `0461acf` | [F] |
| 03-16 | "All 11 BSD preprocessed programs now compile: crypt, df, fgrep, iostat, ls, od, savecore, shutdown, sort, spline, tar" -- 393/393, 0 XFAIL. | `8d81373` | [F] |
| 03-16 | Char packing: `sizeof(char[N])` returns N words (`1f9a89b`) reverted the same day (`0845aed`); byte-packed char arrays implemented instead (`592f982`). `.space` byte/word mismatch (Bug #032). All char pointer arithmetic normalised through `cptr_add`/`cptr_sub`; 0 XFAIL. | `1f9a89b`, `0845aed`, `592f982`, `bc2d012`, `5cd69c4`, `61a8336` | [F] |
| 03-16 | Warning on `char *` to non-`char *` cast introduced. | `b48179a` | [F] |
| 03-17 | The cast diagnostic flips: ERROR by default (`a187aa2`), then WARNING by default (`e1795f1`), then once per site (`6b8e18f`). | three commits | [F] |
| 03-17 | Fix #88 (reg-to-reg char ASSIGN, Bug #046), Fix #89 (K&R `int *` to `char *`: NOT A BUG), Fix #90 (LHS index DIV/MOD, Bug #027). | fixes doc `:2296-2455` | [F] |
| 03-19 | `tools/pcc-docgen.c` added: generates `docs/pcc-nd100-backend/` from source; 168 `@doc` annotations; Bug #091 (Zv `sha zin 1` overflow) fixed with `twolcomp()`; README/an assistant say 469 tests, 208 templates, 91 fixes. PDF build added. | `e28018a`, `717a036`, `ec3ff33` | [F] |
| 03-20 to 03-21 | PDF polish; "Register Emulation Strategy" chapter (14-regstrategy). | `d5c9099`, `4e17b25`, `24e9fcf` | [F] |
| 03-23 | Sub-word FUNARG width (Bug #031 in port numbering, Fix #92 in memory numbering), STASG through register pointer, charptr comparison overflow. | `3998d72`; `docs/old/worklog-2026-03.md:108-131` | [F] |
| 03-23 to 03-26 | `docs/ai-chat.md` (inter-team correspondence) committed and extended. | `git log -- docs/ai-chat.md` | [F] |
| 03-26 | Split I/D support (Change #064, requested by the kernel team): prologue loads NNN into T with `ldt [.word NNN]` (P-relative, I-space) before `jpl csav`; csav reads T. All 475 `.expected` regenerated. | `f0e9964`; `docs/old/worklog-2026-03.md:93-99` | [F] |
| 03-29 to 03-30 | Bug #034 (`while(*s1++ = *s2++)` hoisted read), Bug #036 (ZT for char globals), Bug #037 (struct copy through register pointer), assembler `.byte` flush fix (nd100-as `4997dfc`), cpp output truncation. Several kernel reports closed as NOT A PCC BUG (UEQ misread, stale binaries). Status: 482 tests, 479 pass, 2 XFAIL. | `0925bad`, `2e2cf25`, `871edc9`, `e0c338b`; `docs/old/worklog-2026-03.md` | [F] |

---

## 4. Hardening against the 2.11BSD port: 2026-04-01 to 2026-04-22

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 04-01 | Bug #094 (`*--p` dual pre-decrement) and #095 (mixed pre-dec/post-inc); 32-test char pointer suite (481-512). | `800c29b`, `d99fb26`, `42f9b3f`, `d7bc51b`; `docs/old/worklog-2026-04.md:3-56` | [F] |
| 04-06 | Bug #096 (struct field store at offset > 127 silently dropped; root cause: `rmove`-for-NLEFT does not update the OREG register), #097 (MUL result tracking), #033 (`&buf[N]` global char array offset). | `abcdf8f`, `97bc22c`, `140a57d`; worklog `:58-167` | [F] |
| 04-08 | Bug #098 `(int)char_ptr` now yields the byte address (`T*2+X`); 25 variant tests; this changed the meaning of an idiom used in the kernel (`smd.c:129`) and caused a boot regression that was ruled a kernel-side bug (#099). | `675b73f`, `a4b383b`; worklog `:169-259`; `docs/old/nd100-pcc-project-story.md:205-327` | [F] |
| 04-08 | XFAIL 434/435 (SCONV double to long COLORMAP), Bug #100 (STASG chain), #101 (`*to = *from`), #102 (float deref via struct pointer), `char *` cast made a hard error by default (`-Wno-error=charptr-cast` override), `.compile_fail` test marker. 605/605, 0 XFAIL. Project story document written. | `0ae79dd`, `0e09b31`, `13dd6f8`, `366352b`, `53b2974`, `d032a20`, `9bc760f`; worklog `:230-546` | [F] |
| 04-09 | Bug #105 family (large local arrays overlap the outgoing argument area; far arrays promoted to static), Bug #106 documented as latent, Bug #107 (qsort byte-swap loop restarting: three follow-ups on hoisting). 613/613. | `570eb89`, `81df7c8`, `ffadf33`, `2f44bd9`, `3eed5b1`, `da06f7b`, `04f241b`; worklog `:548-763` | [F] |
| 04-17 | Bug #109 SCONV unsigned to long missing `NRES(RegAD)`. | `31e326e` | [F] |
| 04-22 | Bugs #102/#103 (STASG through pointer corrupts frame: `strip_stasg_umul()`), `AUTOINIT` 16 to 32 (B-2 reserved for the kernel overlay number `_ovno`). 627 tests. | `3f13346`, `d23deee`; worklog `:802-894` | [F] |
| 04-22 | The port's bug numbers collide: "#102" and "#103" are each used for two different bugs inside the April work log, and userland's "#100" was renamed "#103". | `docs/old/worklog-2026-04.md:295-298,502,804-814` | [F] |

---

## 5. Build hygiene, spills and the frame rework: 2026-04-29 to 2026-05-31

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 04-29 to 05-02 | macOS build fixed; configure-generated Makefiles removed from git. | `0492b7a`, `3133d38`, `5907087` | [F] |
| 05-03 | `make docs` / `make clean-docs` targets; Fix #106 (runtime helper scratch computed from NNN at `B[-1]` instead of fixed B-43..B-62); test 639 proves no ~200-word function limit. | `078328d`, `04f868d`, `0b9b624`; fixes doc `:2457-2526` | [F] |
| 05-06 | Fix #104: char struct member at an absolute address (`u.u_error`) went through the byte-pointer path and stored into a BSS shadow; the kernel team had debugged the symptom for "4 months". | `011d1e6`; `docs/old/worklog-2026-05.md:5-48` | [F] |
| 05-10 to 05-11 | Fix #107A/B (spill redirect order in `emit_b_op()`, struct copy scratch guard), Fix #108 (`std i [.word 00]` for a NAME of long type). 664 tests. | `c9b1b40`, `b430e59`; worklog `:50-118` | [F] |
| 05-13 | #109 (store through pointer with shift RHS), #110 (`(int)&s->char_member`), #111 (`sizeof` of a char array; PCONV(ICON 0) in static init), all build warnings cleaned. | `7f0e426`, `3aaf797`, `900ff05`, `7287d83`, `03f9aff`, `b497aa1` | [F] |
| 05-14 | "struct char array members use 1 word per char" (#112) committed and reverted the same day; `spill_near_limit` clamp (#113 in the commit message); 10 spill tests. | `2873593`, `12e4452`, `72d664d`, `bd91319` | [F] |
| 05-16 | Re-entrant large frames: static `_ovf` removed; far locals accessed through `op i ,b -3` with an address preamble; `AUTOINIT` 32 to 80; NNN no longer clamped at 127; `mip/match.c` tracks the mnemonic for the preamble. 708/708. PCONV long to charptr crash and duplicate `register` keyword fixed. Work log and large-frames doc updated. | `bbe65cb`, `0d538ab`, `540356f`, `b6c5484`, `b2b72d0`; `docs/old/nd100-large-frames.md:256-266` | [F] |
| 05-17 | Literal fences added to far-access preambles (split I/D safety: absolute-mode reads went to D-space under PTM=1). 22 large-frame tests. csav/cret documented with step tables. | `724cf78`, `cbecae9`, `087f77f`; `docs/old/nd100-large-frames.md:149-175` | [F] |
| 05-18 to 05-19 | Long-variable test batch (738-760); backend reference regenerated. | `6ac34d1`, `403ae5d` | [F] |
| 05-23 | `AUTOINIT` 80 to 96: `_ovno` moved from B-2 to B-6 because `STD ,B -3` writes D into B-2 (173 kernel instances corrupted the overlay number). The work log records that the kernel team committed this to the PCC repository directly. | `d18f733`; `docs/old/worklog-2026-05-23.md:23-40` | [F] |
| 05-24 | Fix #112 (char struct member = function call crashes gencode). `.expected` regenerated for the offset shift. | `93c07e5`, `a96e361` | [F] |
| 05-25 | `ALCHAR` 16 back to 8: consecutive char members pack two per word (PDP-11 layout). ABI break; three companion fixes (`pftn.c` local alignment, absolute-address fold guard, tests 569/686). 761 tests. | `5849ad3`, `31e3a16`, `ebed618`; `docs/old/worklog-2026-05-23.md:50-101` | [F] |
| 05-29 | Fix #113 (memory numbering): SCONV long to int split into AD and TX templates. 769 tests. | `ece7a9f`, `0cc315c` | [F] |
| 05-31 | Fix #114: `(iop)->_ptr++` inside `while(&&)` hoisted before the loop label; `in_loop_cond` flag added to `cgram.y`; `MIN_NNN=62` floor removed (minimum frame now 14 words). 770 tests. | `e69fec8`; `docs/old/worklog-2026-05-31.md` | [F] |

---

## 6. Loop-hoisting regressions and char-aligned structs: 2026-06-06 to 2026-06-26

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 06-06 | Fix #115A/B/C (`register char` TEMP spill matched byte-pointer templates; `cptr_add`/`cptr_sub` clobbers undeclared; ZS/ZR offset misuse) and #116 (compound charptr-diff comparison). Kernel report "indirect call drops 2nd argument" answered as NOT a PCC bug (`SYS.h` macro). 778 tests. | `7545850`; `docs/pcc-bug-115-*.md` | [F] |
| 06-08 | #117 (`*++p = v` stored at old position), #118 (comma operator evaluated right before left); the #118 fix narrowed the same day after a regression. 796 tests. | `f22d799`, `54f92ea`; `docs/pcc-bug-117-*.md`, `docs/pcc-bug-118-*.md` | [F] |
| 06-11 | #119: the #118 fix hoisted the comma's left operand out of `while`/`for` loops (froze `c = f()`, spun the Bourne shell); gated on `in_loop_cond`. | `942af31`; `docs/old/pcc-bug-119-comma-loop-hoist.md:15` | [F] |
| 06-12 | #120: `classb_reduce` extraction hoisted a non-trivial array index out of a loop condition (Bourne lexer); `spill_to_temp()` keeps it inline. `-Wno-error=charptr-cast` removed from every test (six tests become `.compile_fail`). #121: int-to-char mask `saa 0377` sign-extended, so automatic chars were never truncated; mask now from the literal pool. | `bf9b27e`, `8ebfe34`, `267fb62`; `docs/pcc-bug-120-*.md`, `docs/pcc-bug-121-*.md` | [F] |
| 06-25 | #122 (double-indexed long load), #123 (long unary minus missing `cld`), #124 (UMINUS hard-coded AD, wrong operand negated in `a % -b`), #125 (`__ldiv`/`__lrem` rewritten as 32/32 shift-subtract). | `f7331bf`, `c634bdb`, `500a4dd`; fixes doc `:2528-2683` | [F] |
| 06-26 | #126 (nested char-struct at odd char offset: `offcon()` returns a byte offset), #127 (char-aligned struct copy at odd offset wrote zeros; lowered first to per-byte copies, then to a compact ~48-instruction loop to fit the kernel overlay budget). 816 tests. | `e30bc1e`, `6b9207b`, `f10b6e5`; `docs/pcc-bug-126-*.md`, `docs/pcc-bug-127-*.md` | [F] |
| 06-26 | Regression found by the #126/#127 test sweep (source at odd byte offset in a struct copy); analysis sharpened after a failed fix attempt; a handoff brief written for the next session. Six regression tests 822-827 committed. | `9a18549`, `97f7479`, `25e63c8`; `docs/HANDOFF-charstruct-copy.md:21-82`; `docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md:70-100` | [F] |
| 06-26 to 07-16 | No commits for 20 days. | `git log` | [F] |

---

## 7. Last fixes and documentation refresh: 2026-07-16 to 2026-09-18

| Date | Event | Evidence | Status |
|------|-------|----------|--------|
| 07-16 | Static-init `char *p = sym + N` split into word/byte parts; tests 828-829. | `fffd6c2`, `32fcfef` | [F] |
| 07-18 | Two-global `char *` comparison always false (both NRES(RegTX) loads collapse into one operand); new template with the right operand kept in memory and zzzcode Zu (`chpcomp()`); broke m4 and spell before the fix. Tests 831-836. | `c1fcf5b`, `2012a11`; `arch/nd100/local2.c:577` | [F] |
| 07-19 | Bug #128 (port numbering): `colp[ncol]--` on a `char *[]` element dropped its store-back (2.11BSD `/bin/pr`); fixed by extracting the char pointer RHS to a TEMP. Multi-word argument tests 837-842. | `8ee923c`, `8017b98`, `7eceab7`, `d78595f`; `docs/pcc-bug-128-*.md` | [F] |
| 07-20 | Bug #130: `(long)double` used a single `dnz -020` (16-bit result, SIGFPE above 32767; broke awk). Fixed with `dtofix()` (piecewise DNZ). Bug #131: the first #130 fix put FP constants inline behind literal fences and hung libc `_dp_fnum` (sort, ptx); constants moved to a per-file `.data` block emitted by `ejobcode()`. 842 tests, 0 XFAIL. | `5565f97`, `00a901d`, `e0fb42f`; `docs/old/worklog-2026-07-20.md` | [F] |
| 07-20 to 09-11 | No commits for 53 days. | `git log` | [F] |
| 09-11 | README GitHub links repointed to RetroCoreLabs; nd100-as link corrected to `ragge0/norsk_data`. | `5dd5ed9` | [F] |
| 09-18 | `make help` target; `build-pdf.sh` Mermaid rendering fixed; backend reference regenerated (215 templates, 48 zzzcodes, 128 functions). Branch `doc-update`. | `848420a`, `2f48fd1`; `docs/pcc-nd100-backend/index.md:9-11` | [F] |

---

## 8. Cross-cutting series (one line each, for orientation)

| Series | First | Last | Evidence |
|--------|-------|------|----------|
| Frame convention | fixed NNN=62 (02-14) | variable NNN, no floor, 6 reserved words, NNN passed in T (05-31) | `4e172a0`, `1c53ebb`, `f0e9964`, `d23deee`, `0d538ab`, `d18f733`, `e69fec8` |
| `AUTOINIT` | 0 | 16, 32, 80, 96 | `git log -G'define\s+AUTOINIT' -- arch/nd100/macdefs.h` |
| `ALCHAR` | 8 (skeleton) | 16 (02-14), 8 (05-25) | `git log -G'define\s+ALCHAR' -- arch/nd100/macdefs.h` |
| Large frames | rejected (02-15) | static `_ovf` (03-12), re-entrant indirect B (05-16) | `06043b5`, `0d538ab` |
| Char pointer arithmetic | `min UL` / `cptr_sub` (skeleton) | all through `cptr_add`/`cptr_sub`, static-init split (07-16) | `5cd69c4`, `fffd6c2` |
| `classb_reduce` | Level 1-4 (03-12) | Levels 5-6 (03-15); `spill_to_temp` inline form (06-12) | `1ac2931`, `997f783`, `bf9b27e` |
| Char cast diagnostic | warning (03-16) | error, warning, warning-once (03-17); error by default (04-08); override banned in tests (06-12) | `b48179a`, `a187aa2`, `e1795f1`, `53b2974`, `8ebfe34` |
| Floating point | none | hardware 48-bit (03-15); mixed-type extraction (03-16); 32-bit `dtofix` (07-20) | `fe962f1`, `8d81373`, `e0fb42f` |
| Test suite size | 0 | 112 (02-14), 122 (02-17), 158 (03-07), 393 (03-16), 469 (03-19), 613 (04-09), 708 (05-16), 770 (05-31), 842 (07-20) | commit messages and work logs |
| XFAIL count | 2 (02-14) | 0 (02-17), 5-7 (03-07), 0 (03-09), up to 6 (03-15), 0 (03-16), 3 (04-01), 0 (04-08 onward) | `git log --diff-filter=AD -- 'tests/nd100/*.xfail'` |
| Backend source size | table.c 680 / local.c 470 / local2.c 886 lines | 2126 / 2823 / 3168 lines | `wc -l arch/nd100/*.c` |

---

## 9. Known gaps in this timeline

- **[M]** Nothing in the repository records why the port was started or who requested it.
- **[M]** The port-team bug reports (`Bug #013` to `#131`) live outside this repository (`bsd211_481:tools/`, 92 `pcc-bug-*` files on this machine); only their relays and the compiler-side analyses are here.
- **[U]** Three numbering systems overlap: the compiler's own "Fix N" (`docs/old/nd100-assembler-fixes.md`), the port teams' "Bug #NNN" (kernel and userland kept separate sequences, so numbers collide), and the numbers in the maintainer's private notes. Commit messages switch from the first to the second around 2026-03-15 and use "fix #N" with port numbers from 2026-05-24. The same number can name different bugs (for example "#113": spill clamp in `72d664d`, duplicate `register` keyword in `docs/old/worklog-2026-05-16.md:13`, SCONV long to int in `ece7a9f`).
- **[M]** No evidence of execution on physical ND-100 hardware; every run-level result cites the `nd100x` emulator.
- **[U]** Test counts quoted above come from commit messages and logs written at the time; the suite has 842 `.c` files today and the last recorded run (2026-07-20) reports 842 pass, but no run was performed for this reconstruction.
