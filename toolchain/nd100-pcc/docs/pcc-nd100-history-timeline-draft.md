# PCC on the ND-100: dated timeline (draft for correction)

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


Step 1 of the history book. Nothing below is prose yet; this is the skeleton
that the chapters will hang on, shown for correction before a word of
narrative is written. Every row names its evidence. Rows marked **BSD** come
from the 2.11BSD port repository (`$BSD211_DIR`, 601 commits, 2026-03-08 to
2026-08-10), which is outside this tree; they are included because the book
must say what BSD demanded of the compiler. Rows marked **?** are things the
record does not explain; they are collected again in the last section as
questions for the maintainer.

Conventions: `hash` = `git show hash` in this repository; `bsd:hash` = the
same in the port repository; `old/<file>:<line>` = a document in `docs/old/`.
The longer evidence tables from the first reconstruction are in
`pcc-nd100-timeline.md` and `pcc-nd100-evidence-index.md`.

---

## 0. What was inherited (before 2026-02-12)

| When | What | Evidence |
|------|------|----------|
| 2021-11-21 to 2023-08-20 | Ragge's skeleton backend exists in his own tree: `order.c` v1.9, `table.c` v1.10, `local2.c` v1.22, `code.c` v1.16, `local.c` v1.23, `macdefs.h` v1.20 | `$Id$` lines, `git show 1a066c6:arch/nd100/<file>` line 1 |
| 2021-12-18 | The ND-100 peephole optimiser is a copy of the Nova one (`$Id: cc2.nova.c,v 1.2`) | `git show 1a066c6:cc2/cc2.nd100.c` line 1 |
| 2023-10-17 | Upstream PCC snapshot: `1.2.0.DEVEL`, CVS root `pcc.ludd.ltu.se:/cvsroot` | `DATESTAMP`, `configure.ac:5`, `CVS/Root` |
| 2026-02-12 11:26 | Ragge's tarball `arch/nd100.tgz` (six files, byte-identical to the committed `arch/nd100/`); the directory is absent from `arch/CVS/Entries` | `tar tvzf arch/nd100.tgz`; `arch/CVS/Entries` |
| skeleton state | 94 templates (680 lines), 19 zzzcode letters, `twolcomp()` and `COLORMAP()` present, csav/cret prologue convention present, `SZPOINT` 32 for `char *`, `SZFLOAT` 48, `ALCHAR 8`, `AUTOINIT 0`; 12 `!!!!` markers in `table.c`, 4 in `local2.c`; no tests, no runtime, no docs | `git show 1a066c6:arch/nd100/*`; `grep -c '!!!!'` |
| **?** | Who asked for the port, and what ragge and Ronny agreed before 2026-02-12 | not in the record |
| **?** | Which ND-100 model or variant is the target (ND-100, ND-110, ND-120?), and whether only the emulator was ever the target | only "nd100x" appears; no model named in the compiler tree |

## 1. Bring-up: 2026-02-12 to 02-19 (23 commits)

| Date | Event | Evidence |
|------|-------|----------|
| 02-12 | Import, 520 files, "original version from ragge" | `1a066c6` |
| 02-13 | First day of assembling compiler output: six assembler bugs (double free in `delay_reload()`, SEGV in `relocate()`, SKP operand parser, SAA range, missing `rexo`, missing `cm2`) | `old/nd100-assembler-fixes.md:10,18-259` |
| 02-13 | Dated inventory: 110 tests compile and assemble, 10 run; struct args/return XFAIL; char locals "worked around, NOT FIXED"; no FP, no bit fields, no `alloca` | `old/nd100-compiler-challenges.md:1272-1461` |
| 02-14 | Fixed 62-word frame to stop caller/callee mismatch corrupting arguments; templates for DIV/MOD/shifts/comparisons/globals/long add-sub; `lib/nd100/` created (crt0, csav, cret, cptr_sub, `__lsh`, `__rsh`, `__ursh`); 112 tests; the old project notes and the fix log start | `4e172a0` |
| 02-14 | `ALCHAR` 8 to 16: every `char` gets a whole word | `bbf1b82` |
| 02-15 | HALT added to emulator and assembler so `crt0` can stop; byte stores; char array base; unary minus carry bug; stack moved out of shadow memory | `9202e40`, `2019269`; fix log 526-735 |
| 02-15 | Struct-by-value arguments (`strip_starg()`, ZO) | `4d5cdf4` |
| 02-15 | Run-level tests link with `nd100-ld` instead of concatenating sources | `3013955` |
| 02-15 | Branch relaxation: every jump becomes `jmp i [.word L]`; literal fences; functions of 350+ instructions assemble | `05310aa` |
| 02-15 | RMPY multiply template; char pointer EQ/NE (Zv); `setbin()` MINUS rewrite; `notoff()` restricted | `1f3b57c`, `f1c6bf8` |
| 02-16 | `cptr_add`/`cptr_sub` `T*2` overflow fixed with delta arithmetic (Fix #35); dash `echo` corrupting `\0` in the runner | `0bd634b` |
| 02-16 | cc2 peephole: `optfence`/`optload`/`optdead`, 332 lines (2.4%) removed; `setorder()` CLASSB-first; menu_test; six design documents committed | `341e40e`, `861f2fc` |
| 02-16 | Assembler realloc and string-table bugs found with the 2651-line menu_test | fix log 1141-1192 |
| 02-17 | Struct return by hidden first argument (Fix 40); 122/122, first zero-XFAIL state | `d5b5f0c` |
| 02-19 | `ninval()` stub silently dropped every initialised global; fixed, `arch/nd100/BUGS.md` written | `6026c3f` |
| 02-19 | Loop diagnostic tests; loop-bug analysis begins | `d575700`, `5adb447` |
| 02-19 to 03-07 | Sixteen days without commits | `git log` |
| **?** | What was done in those sixteen days (the port repository does not exist before 03-08) | not in the record |

## 2. Loops, XFAIL campaign, long support: 2026-03-07 to 03-11

| Date | Event | Evidence |
|------|-------|----------|
| 03-07 | Fix #41: loop/global bug chased through `loop_test3_minimal`; final report says the addressing "was correct all along" and the only change was excluding cxxcom from the build; the two reports disagree on which loop test failed | `f046c56`..`7a4b1f4`; `git:nd100-fix-41-final.md:11,63-69`; `git:nd100-loop-bug-analysis.md:21-28` |
| 03-07 | Fix #42 (`optldd` peephole) superseded the same day by Fix #43 (`NEVER(RegD)`, "other LLM's suggested fix"); `optldd` removed | `c0cd3ff`, `fe961e0`, `c51531b`, `f93d180` |
| 03-07 | Tests 126-145 with 5 XFAIL; five planning documents in one commit; Fixes #44B, #44, #45; long comparisons left as "research" | `0365da8`, `ca3bea1`, `41aa9ca`, `1cbaa0f` |
| 03-08 | Twenty commits on 32-bit `long`: NE investigation, `oconvert()` workaround, `__lmul.s`, WIP SBREG templates, Fix #47 (ordered comparisons, `twolcomp()` MSW-first). Three plan/investigation files left at the repository root | `b9585b9`..`561da87`; `old/LONG_*`, `git:INVESTIGATION_FIX47.md` |
| **BSD** 03-08 | The port repository starts: "original sources for bsd 2.11 v481", nd100 machine directory, kernel Makefile | `bsd:20d25e6a`..`bsd:8a7d3e61` |
| 03-09 | Fix #48: long EQ/NE, `__lmul.s` rewrite, pair-aware `rmove()`; the `trees.c` NE hack removed; 168/168. Code restyled to KNF. "BSD kernel compilation support" Fixes #49-54 (long shifts, char global stores, STASG+SNAME, OREG base T/A, `__ldiv`/`__lrem`). #55, #56 | `2d88fc6`, `39173b8`, `df5fd57`, `31b3a36`, `a30e77d` |
| **BSD** 03-09/10 | Kernel phases: traps, clock, console, MMS-2 paging, u-area, SMD driver, fork, user-mode entry, sysent dispatch, "add BSD 2.11 libc for ND-100" | `bsd:9fda0005`..`bsd:0c2f42a5` |
| 03-10 | Fix #57 (long constant into TX), #58 (STD/LDD move two registers: helpers rewritten), #59 (first COLORMAP fix: MOD/DIV extracted near char pointers), #60 (RDIV halving), #61-#63 | `18d2307`, `e173d43`, `bb87410`, `abb856e`, `496f1db`, `e25efe2` |
| 03-11 | Fixes #64-#69; assembler binary renamed `nd100-as` | `37c9c9d`, `a81d968`, `292130f`, `6947023`, `8a66b46` |

## 3. Register pressure, frames, FP, BSD userland: 2026-03-12 to 03-31

| Date | Event | Evidence |
|------|-------|----------|
| 03-12 | `classb_reduce()` in `clocal()`: automatic extraction when two CLASSB pairs would be needed; 60 char pointer tests | `1ac2931`, `17883f4` |
| 03-12 | Variable frame `NNN = max(locals+args, 62)`, `AUTOINIT` 0 to 16, NNN stored at B-1; frame briefly 126 words; `bsd-kernel-frame-update-prompt.md` written for the BSD side | `1c53ebb`, `d179d44`; `old/bsd-kernel-frame-update-prompt.md` |
| **BSD** 03-12 | Kernel adopts the variable NNN convention the same day; audit of `char*`/`caddr_t` casts; exec, fork/wait, sleep/wakeup, console TTY, shell; 9 of 12 userland programs link | `bsd:231a41e5`, `bsd:72140603`, `bsd:edfe36a3`, `bsd:c3b1c288` |
| 03-12 | Static `_ovf` overflow spill for frames over 127 words; self-recursion rejected; Fix #79 OREG base; char initialisers as `.word` (#75); Fix #76-#78 | `06043b5`, `825dea5`, `d78bc01` |
| 03-13/14 | Fix #81 (`notoff()` far OREGs), #82 (spill timing in `myreader()`), #83; "return value required" downgraded to warning | `9aecd81`, `86429cf`, `a8907bd` |
| **BSD** 03-14 | Userland catalogue, "PCC bug reports"; 75 programs on disk | `bsd:f5b6af1a`, `bsd:e68a02df` |
| 03-15 | Hardware floating point in one commit (48-bit FPP, `NDFLOAT`, `fcret.s`); 355 tests | `fe962f1` |
| 03-15 | Port-team bug numbers appear in commit subjects ("bugs 013-016", "Fix #017", "Bug 019"): second numbering system starts | `a012316`, `6fd6cdd`, `2b01d23` |
| 03-15 | Fifteen COLORMAP commits for grep/od/df/fgrep/crypt/tty/uiomove; `classb_reduce` levels 5 and 6; `MAXLOOP` increase reverted after "bad sed edit"; failed sort/spline attempts cleaned up; the only merge commit in the history; six XFAIL reproducers 384-389 | `4fcd294`, `997f783`, `14312a3`, `a75d303`, `61ef80d`, `22d20a2`, `0461acf` |
| **BSD** 03-15 | "installed PCC missing claimed fixes" (v3 report); console input rewritten from clist to ring buffer | `bsd:6f73fcc8`, `bsd:088fad3e` |
| 03-16 | "All 11 BSD preprocessed programs now compile" (crypt, df, fgrep, iostat, ls, od, savecore, shutdown, sort, spline, tar): 393/393, 0 XFAIL | `8d81373` |
| 03-16 | `sizeof(char[N])` returning N words committed and reverted within the day; byte-packed char arrays instead; `.space` byte/word bug (#032); all char pointer arithmetic through `cptr_add`/`cptr_sub`; `char *` cast warning introduced | `1f9a89b`, `0845aed`, `592f982`, `bc2d012`, `5cd69c4`, `b48179a` |
| **BSD** 03-16 | "Split complex write() calls in _flsbuf (fixes stdio output!)"; userland "101 OK, 106 on disk" then 105/110; `bmap()` block-number bug; a wrong `copy()` fix reverted | `bsd:60ad2984`, `bsd:99f4cb68`, `bsd:ec30b029`, `bsd:d13f589c`, `bsd:ba71661b` |
| 03-17 | Cast diagnostic flips ERROR, WARNING, once-per-site in three commits; Bug #045; Fixes #88-#90 (#89 "K&R prototypes: not a bug") | `a187aa2`, `e1795f1`, `6b8e18f`, `36aa8d9` |
| **BSD** 03-17/18 | Filesystem `int*`/`char*` round-trip casts eliminated; `_flsbuf` unsigned char arg layout; "charptr diff workaround" | `bsd:3818e2b4`, `bsd:efd1b5ef` |
| 03-19 | `tools/pcc-docgen.c` and the generated backend reference; 168 `@doc` annotations; Bug #091 (Zv `sha zin 1` overflow) fixed with `twolcomp()`; PDF build | `e28018a`, `717a036` |
| **BSD** 03-19 | "char*==NULL comparison broken -- malloc succeeds but ignored" (the report that became Bug #91) | `bsd:6d2259ee` |
| 03-21/23 | Register-strategy chapter; Bug #031 (sub-word FUNARG width: 8/16 = 0 words), #033 (STASG through register pointer), #091 | `24e9fcf`, `3998d72`; `old/worklog-2026-03.md:108-131` |
| 03-23/26 | `ai-chat.md` correspondence log committed and extended | `git log -- docs/ai-chat.md` |
| 03-26 | Change #064: prologue loads NNN into T with a P-relative `ldt` for split I/D; csav reads T; 475 `.expected` regenerated | `f0e9964`; `old/ai-chat.md:1510-1530` |
| **BSD** 03-26 | libc: `ldt` prologues for hand-coded assembly; "doprnt -- ALL skip-if-zero conditions were inverted"; PTM csav fix | `bsd:1c0c1f71`, `bsd:a0ddbab8`, `bsd:762b80e6` |
| **BSD** 03-29 | "FOUND IT: PCC compiles while(*s1++=*s2++) as infinite loop" | `bsd:af32cda4` |
| 03-29/30 | Bug #034 (that loop: L4 extraction hoisted the read), #036 (ZT for char globals), #037; assembler `.byte` flush; cpp output truncation; kernel reports closed as UEQ misreads or stale binaries. 482 tests, 2 XFAIL | `0925bad`, `2e2cf25`, `871edc9`, `e0c338b`; `old/worklog-2026-03.md` |

## 4. Hardening against the port: 2026-04-01 to 04-22

| Date | Event | Evidence |
|------|-------|----------|
| 04-01 | Bugs #094, #095 (pre-decrement char pointers); 32-test char pointer suite | `800c29b`, `d99fb26`, `42f9b3f` |
| **BSD** 04-01 | user `crt0` argv for the new stack layout; `realloc` char* parameter mismatch "(Bug #089 class)"; long/int struct assignments | `bsd:7bae0882`, `bsd:c907ae53`, `bsd:4921384c` |
| **BSD** 04-03 | "147/156 syscalls (94%), split I/D plan" | `bsd:76fb22e1` |
| 04-06 | #096 (struct store at offset > 127 silently dropped), #097 (MUL result tracking), #033 (`&buf[N]` global char array) | `abcdf8f`, `97bc22c`, `140a57d` |
| 04-08 | #098: `(int)charptr` now yields `T*2+X`; this changed a kernel idiom (`smd.c:129`) and caused a boot regression ruled kernel-side (#099) | `675b73f`, `a4b383b`; `old/worklog-2026-04.md:169-259` |
| **BSD** 04-08 | Kernel follow-ups to #098: `smd` reads the word-address half of `b_un.b_addr`; `copyin`/`copyout` via `int*` extraction | `bsd:b5d63578`, `bsd:07bc0917` |
| 04-08 | XFAIL 434/435 (SCONV double to long COLORMAP), #100 (STASG chain), #101, #102 (float deref via struct pointer), cast made a hard error by default, `.compile_fail` marker, project story written; 605/605 | `0ae79dd`, `0e09b31`, `13dd6f8`, `366352b`, `53b2974`, `d032a20`, `9bc760f` |
| 04-09 | #105 family (large local arrays overlapping the argument area; far arrays promoted to static), #106 documented latent, #107 (qsort byte-swap loop restarting, three follow-ups on hoisting); 613/613 | `570eb89`, `81df7c8`, `ffadf33`, `2f44bd9`, `3eed5b1`, `da06f7b`, `04f241b` |
| 04-17 | #109 SCONV unsigned to long | `31e326e` |
| 04-22 | #102/#103 STASG through pointer (`strip_stasg_umul()`); `AUTOINIT` 16 to 32 (B-2 for the kernel overlay number `_ovno`); 627 tests | `3f13346`, `d23deee` |

## 5. Build hygiene, spills, the frame rework: 2026-04-29 to 05-31

| Date | Event | Evidence |
|------|-------|----------|
| 04-29 to 05-02 | macOS build; configure-generated Makefiles untracked | `0492b7a`, `3133d38` |
| 05-03 | `make docs`; #106: helper scratch computed from NNN at B-1 instead of fixed B-43..B-62 | `078328d`, `04f868d` |
| 05-06 | #104: `u.u_error` (char member at an absolute address) stored into a BSS shadow; "4 months of kernel debugging" | `011d1e6`; `old/worklog-2026-05.md:5-48` |
| 05-10/11 | #107A/B (spill redirect order, struct copy scratch guard), #108 (`std i [.word 00]` for a long NAME) | `c9b1b40`, `b430e59` |
| 05-13 | #109-#111 (store through pointer with shift, `(int)&s->char_member`, `sizeof` of a char array); all build warnings cleaned | `7f0e426`, `3aaf797`, `900ff05`, `03f9aff` |
| 05-14 | "struct char array members use 1 word per char" committed and reverted the same day (test 699 came and went with it); `spill_near_limit` clamp | `2873593`, `12e4452`, `72d664d` |
| 05-16 | Re-entrant large frames: `_ovf` removed, far locals via `op i ,b -3`, `AUTOINIT` 80, no NNN clamp, `mip/match.c` tracks the mnemonic; 708/708. PCONV long to charptr crash; duplicate `register` keyword accepted | `bbe65cb` (wip), `0d538ab`, `540356f` |
| 05-17 | Literal fences in far-access preambles (absolute-mode reads went to D-space under PTM=1) | `724cf78` |
| 05-23 | `AUTOINIT` 80 to 96: `_ovno` moved to B-6 because `STD ,B -3` writes D into B-2 (173 kernel instances corrupted the overlay number). Work log: committed by the kernel team directly, then validated | `d18f733`; `old/worklog-2026-05-23.md:23-40` |
| 05-24 | #112 (char member = function call crashed gencode) | `93c07e5` |
| 05-25 | `ALCHAR` 16 back to 8: chars pack two per word (PDP-11 layout); ABI break | `5849ad3` |
| 05-29 | SCONV long to int split into AD and TX templates | `ece7a9f` |
| 05-31 | #114: `(iop)->_ptr++` hoisted before the loop label; `in_loop_cond` added to `cgram.y`; `MIN_NNN=62` removed (minimum frame 14 words); 770 tests | `e69fec8` |

## 6. Loop hoisting and char-aligned structs: 2026-06-06 to 06-26

| Date | Event | Evidence |
|------|-------|----------|
| 06-06 | #115A/B/C (`register char` TEMP spill matching byte-pointer templates; helper clobbers undeclared; ZS/ZR offset misuse), #116; "indirect call drops 2nd argument" answered as a `SYS.h` macro bug | `7545850`; `old/pcc-bug-115-*.md` |
| 06-08 | #117 (`*++p = v` stored at the old position), #118 (comma operator order); #118 narrowed the same day | `f22d799`, `54f92ea` |
| 06-11 | #119: the #118 fix hoisted the comma's left operand out of loops (spun the Bourne shell) | `942af31` |
| 06-12 | #120 (`classb_reduce` froze a loop-condition index; `spill_to_temp()`); the cast escape hatch removed from every test (six tests become `.compile_fail`); #121 (`saa 0377` sign-extended: chars never truncated) | `bf9b27e`, `8ebfe34`, `267fb62` |
| **BSD** 06-12 | Port status: boots to a shell prompt, 119 userland programs compile, 8 run via fork/exec, the shell's stak argv builders are the one blocker | `$BSD211_DIR/docs/PORT-STATUS.md` (updated 06-12, committed `bsd:6604e331` 07-03) |
| 06-25 | #122 (double-indexed long load), #123 (long unary minus missing `cld`), #124 (UMINUS hard-coded AD), #125 (`__ldiv`/`__lrem` rewritten as 32/32 shift-subtract) | `f7331bf`, `c634bdb`, `500a4dd` |
| 06-26 | #126 (`offcon()` returns byte offsets for char-aligned aggregates), #127 (char-aligned struct copy: per-byte, then a ~48-instruction loop to fit the kernel overlay budget); tests 822-827; regression found by the sweep (source at non-zero byte offset) analysed, one fix attempt reverted, handoff written | `e30bc1e`, `6b9207b`, `f10b6e5`, `9a18549`, `97f7479`, `25e63c8`; `old/pcc-bug-charstruct-copy-byte-offset-src-regression.md` |
| 06-26 to 07-16 | Twenty days without commits | `git log` |

## 7. Last fixes, and the port reaching multi-user: 2026-07-05 to 09-18

| Date | Event | Evidence |
|------|-------|----------|
| **BSD** 07-04/05 | Overlay VA reclaim step 2b; interrupt-driven serial TX; "multi-user login: init/getty/login on console + auto-probe all serial ports" | `bsd:4c6071bd`, `bsd:cd895812`, `bsd:6f4a2b17` |
| **BSD** 07-06 | login env/cwd (char* byte offset honoured for `chdir`), `ps` repaired, CodeQL queries for the char* byte-offset bug class | `bsd:f6a8153a`, `bsd:95988e39`, `bsd:4d6eafe2` |
| **BSD** 07-10 | Shell I/O redirection fixed; "map all 120 userland commands -- GREEN 79/120", then 92; multi-user boot added to the harness | `bsd:e9f39fe2`, `bsd:968b5d7e`, `bsd:0d5c45a6`, `bsd:f98e86b3` |
| 07-16 | Static-init `char *p = sym + N` split into word and byte parts | `fffd6c2` |
| 07-18 | Two-global `char *` comparison always false (both loads demand the single TX pair); template with the right operand in memory, zzzcode Zu; broke m4 and spell before | `c1fcf5b` |
| 07-19 | #128: `colp[ncol]--` on a `char *[]` element dropped its store-back (2.11BSD `pr`) | `7eceab7`; `old/pcc-bug-128-*.md` |
| 07-20 | #130: `(long)double` used one 16-bit `dnz` (awk died on `500*600`); `dtofix()`. #131: the first fix's inline constants behind fences hung libc's `%f` (sort, ptx); constants moved to end of file. 842 tests | `e0fb42f`; `old/worklog-2026-07-20.md` |
| **BSD** 07-11 to 08-10 | `su` fixed, LIBC_STACKGUARD, pty harness, Winchester controller work (last commit) | `bsd:2b7f0f1d`, `bsd:f3d24aa7`, `bsd:51939933` |
| 07-20 to 09-11 | Fifty-three days without compiler commits | `git log` |
| 09-11 | README links repointed to RetroCoreLabs; nd100-as link corrected to `ragge0/norsk_data` | `5dd5ed9` |
| 09-18 | `make help`; PDF Mermaid fix; backend reference regenerated (215 templates, 48 zzzcodes); documentation reconstruction and reorganisation on branch `doc-update` | `848420a`, `2f48fd1`, `4b5cc3b`..`2e825c3` |

## 8. Dead ends and reversals (each will get its own paragraph)

| What | Evidence | Outcome |
|------|----------|---------|
| 16-bit encoded byte pointers recommended as the end state | `old/nd100-byte-pointer-strategy.md:416`; `old/nd100-challenges-explained.md:1531-1539` | never implemented; **?** the record does not say why |
| L register as a fifth general register | `old/nd100-challenges-explained.md:850-1038`; `old/nd100-stack-frames.md:891-908` | analysed, rejected in favour of higher-impact work |
| `optldd` peephole (Fix #42) | `fe961e0`, `f93d180` | replaced the same day by a template constraint |
| Fix #41 as a codegen bug | `git:nd100-loop-bug-analysis.md:8-13` vs `git:nd100-fix-41-final.md:11,68` | closing report: addressing was correct; **?** what the actual cause of the failing runs was |
| Long `!=` as a "frontend U* transformation" with explicit SOREG templates | `git:LONG_INVESTIGATION_REPORT.md:5,39-58`; `git:LONG_SUPPORT_PLAN.md:12-13` | shipped fix removed UMUL-stripping blocks in `trees.c` and used SBREG constraints (`561da87`, fix log 1644-1701); interim `oconvert()` hack removed (`2d88fc6`) |
| `sizeof(char[N])` = N words | `1f9a89b` then `0845aed` | reverted within the day |
| One word per struct char member (#112, May) | `2873593` then `12e4452` | reverted the same day; eleven days later the opposite (`ALCHAR 8`) |
| Static `_ovf` overflow area | `06043b5` | removed `0d538ab` (not re-entrant) |
| `MIN_NNN=62` | `1c53ebb` | removed `e69fec8` |
| `MAXLOOP` increase | `a75d303` | reverted ("bad sed edit") |
| Failed sort/spline fix attempts | `61ef80d` "clean up failed sort/spline fix attempts, restore stable baseline" | **?** what those attempts were (the commit only removes them) |
| Kernel team's rdcr/rinc theory for #114 | `old/worklog-2026-05-31.md:58-68` | shown algebraically equivalent; real cause was hoisting |
| Scratch-slot aliasing as the cause of #131 | `old/pcc-bug-131-*.md:93-98` | disproved by bisection; inline constants were the cause |
| Extending the #127 byte loop to local destinations | `old/HANDOFF-charstruct-copy.md:65-74` | reverted; regression still recorded open |
| `-Wno-error=charptr-cast` escape hatch | `53b2974` provided it; `8ebfe34` banned it in tests | six tests became `.compile_fail` |

## 9. What BSD had to change on its side (only what the two trees show)

| Change in the port | Why the compiler forced it | Evidence |
|--------------------|----------------------------|----------|
| Kernel `mch_csv.s` with its own csav/cret/`cptr_add`/`cptr_sub`, leaf-function argument access through `[B-1]` | the variable-NNN convention and split I/D | `$BSD211_DIR/usr/src/sys/nd100/mch_csv.s` header; `bsd:231a41e5` |
| `SYS.h` `SYSCALL_CP`/`SYSCALL_CPCP` macros | `char *` arguments are two words | `$BSD211_DIR/usr/src/lib/libc/nd100/sys/SYS.h:92-116` |
| `nd_putc.c`, `nd_getc.s` replacing the putc/getc macros | reported Bug #066 (`_ptr++` on a struct member), later found not reproducible on the compiler side | those files' headers; `old/worklog-2026-03.md:54-60` |
| `atol.c` written in a different form than `atoi` | "PCC workaround: computing n = n*10 + *p++ - '0' directly" (report `pcc-bug-long-charderef-postinc.md`, external) | `$BSD211_DIR/usr/src/lib/libc/nd100/gen/atol.c:27-30` |
| `vfprintf.c` argument-list handling | `_doprnt`'s `int *argp` is one word; K&R call shifts the list | that file, lines 6-18 |
| `smd.c` reads the word-address half of `b_un.b_addr`; `copyin`/`copyout` via `int*` | #098 changed `(int)charptr` to the byte address | `bsd:b5d63578`, `bsd:07bc0917` |
| `user.h`: "BLOCKED: PCC Bug #3 (char struct members at absolute addresses)"; NNN clamp note | #104; the static spill era | `$BSD211_DIR/usr/src/sys/nd100/kinclude/sys/user.h:16-31` |
| 94 `char *` patches to userland sources (`patches/charptr/`), 71 in `03-charptr/`, one large-frame and one long-int patch (both `ls.c`), 50 manual patches (awk, shell, ps, ptx, ...) | the two-word `char *` and the cast error | `$BSD211_DIR/usr/src/bin/nd100/patches/` listing |
| `pr.c` manual patch | #128 before it was fixed | `old/pcc-bug-128-*.md:125` |
| CodeQL queries for the char* byte-offset / `caddr_t` cast bug classes | recurring class of port-side bugs | `bsd:4d6eafe2`, `bsd:05158142` |
| **?** | Which of the 94 charptr patches are still needed after the June cast error, and which were workarounds for since-fixed compiler bugs | not derivable from this tree |

## 10. Numbers that will appear in the book (all as of 2026-09-18)

| Item | Value | Evidence |
|------|-------|----------|
| Commits, months | 336 before this branch; Feb 23, Mar 179, Apr 48, May 52, Jun 20, Jul 11, Sep 3 | `git log` |
| Backend growth | table.c 680 to 2126 lines (94 to 215 entries); local.c 470 to 2823; local2.c 886 to 3168 (19 to 48 zzzcodes); cc2 533 to 1022 | `wc -l`; `git show 1a066c6:...` |
| Commits per backend file | local.c 78, table.c 73, local2.c 70, order.c 15, code.c 11, macdefs.h 11; cgram.y 10, trees.c 9, match.c 5 | `git log --oneline -- <file> \| wc -l` |
| Machine-independent files touched | 24 files, 473 insertions | `git diff --stat 1a066c6 HEAD -- mip cc common` |
| Tests | 842 `.c`; 0 `.xfail`; 7 `.compile_fail`; 464 `.preprocess`; 82 `.linklibs` | `ls tests/nd100` |
| Most-regenerated `.expected` files | `377_colormap_grep_real` 26 times, `344_spill_charptr_compare` 24, `117_strmanip` 24, `388_fgrep_colormap` 23, `115_itoa` 23 | `git log --format= --name-only -- 'tests/nd100/*.expected' \| sort \| uniq -c` |
| Remaining in-tree markers | `code.c:244` "XXX - fix genswitch"; `macdefs.h:159` "XXX - char *" on `PCLASS`; `local2.c:2240` "XXX should this go away now?" on `shtemp()`; `cc2.nd100.c:479,549` "FIXME long distance" | `grep` |
| `!!!!` markers | 12 in the skeleton `table.c`, 0 now | `grep -c` |
| Runtime helpers | 17 `.s` files; Makefile lists 10 | `ls lib/nd100` |
| Frame constants | `AUTOINIT` 0, 16, 32, 80, 96; `ALCHAR` 8, 16, 8; NNN fixed 62, 126, variable | `git log -G` |

## 11. Questions for the maintainer (the record does not answer these)

1. Who initiated the port and what was agreed with ragge before 2026-02-12? Was the skeleton written for this project or earlier?
2. Which ND-100 family member is the target, and has any binary ever run on physical hardware? Every run-level statement in the tree cites `nd100x`.
3. Why was the 16-bit encoded byte pointer (Option B of February) never attempted? The February documents recommend it; no later document mentions the decision.
4. What happened between 2026-02-19 and 03-07, and between 06-26 and 07-16?
5. Fix #41: what was the real cause of the failing loop tests? The closing report says a rebuild fixed it and the only code change was the cxxcom exclusion.
6. Fix #43 is described as "other LLM's suggested fix"; Fix #42 credits "ChatGPT's analysis". Which tools were used, and does Ronny want that stated in the book or left out?
7. Commit `61ef80d` removes "failed sort/spline fix attempts". What were they?
8. The kernel team committed `d18f733` (AUTOINIT 96) directly. Who is "the kernel team" and "the userland team": separate people, or roles in one person's sessions?
9. Is the char-aligned struct copy regression of 2026-06-26 still open? No commit after that date mentions it.
10. Who provides `ulmod`? `local.c:945-957` calls it for `unsigned long %`; it is in neither `lib/nd100/` nor the port's libc directory that was checked.
11. Was the qsort crash of 2026-06-06 ever explained? The relay ends with "send us the actual qsort.c".
12. `ALCHAR` went 8 (skeleton), 16 (02-14), 8 (05-25). Was the 02-14 change a deliberate choice or a workaround for the char-local bug of that day?
13. Which of the 94 charptr patches in the port are still required after the June cast error and the fixes since?
14. Is the "RetroCore (C#) emulator" mentioned in Fix 48 (fix log line 1758) a second emulator that was used, and where is it?
15. Does Ronny want the book to name the three bug-numbering systems as such, or to renumber everything into one sequence for readability (with a crosswalk)?

---

## 12. Ronny's proposed introduction, checked claim by claim

Ronny supplied a draft chapter 1 ("Teaching C to Speak Nord") on 2026-09-18.
Under the no-invention rule each of its statements was checked against this
tree or a citable outside source. Verdicts: **KEEP** (sourced), **REWORD**
(the source supports a weaker or different statement), **CUT or ASK** (no
source found; Ronny can supply one or the sentence goes).

| Statement in the draft | Verdict | Source or problem |
|------------------------|---------|-------------------|
| "The project began with a sentence that should not have worked: let us run Berkeley Unix on a Norwegian minicomputer" | CUT or ASK | No record of how the project began (open question 1). If Ronny says this is how it started, it can stay as Ronny's own statement, attributed. |
| 2.11BSD is "the last serious BSD for a 16-bit machine", PDP-11 software "down to its bones" | REWORD | 2.11BSD was released for the PDP-11 in 1991/1992 and was still receiving patches in the 1990s (patch level 195 by November 1994; this port uses "v481", `bsd:20d25e6a`). "Last serious" is opinion; say "the last BSD for the PDP-11". Sources: https://gunkies.org/wiki/2.11BSD , https://wfjm.github.io/home/211bsd/ |
| "assumes separate instruction and data spaces, overlaid kernels" | KEEP | Same sources: 2.11BSD needs split I/D (64 KB text + 64 KB data) and uses kernel overlays. The port's own overlay work is in `bsd:4c6071bd` and `d18f733` (`_ovno` slot). |
| "a C compiler that has been beaten into shape by a decade of people" | KEEP as voice | PCC "debuted in Seventh Edition Unix" (1979) and "shipped with BSD Unix until the release of 4.4BSD in 1994". Source: https://en.wikipedia.org/wiki/Portable_C_Compiler |
| ND-100 "built by Norsk Data in Oslo from 1979" | KEEP | "introduced in 1979", "a 16-bit minicomputer series", "based on, and backward compatible with, the Nord-10 line"; Norsk Data "founded in 1967" in Oslo, "dissolved in 1992". Sources: https://en.wikipedia.org/wiki/ND-100 , https://en.wikipedia.org/wiki/Norsk_Data |
| "16-bit, microcoded" | KEEP | "The ND-100 series had a microcoded CPU" (same ND-100 article). |
| "CISC" | CUT | Not in the sources checked; nothing in this tree says it either. |
| "thought about in octal" | KEEP, cite the tree | Every generated constant and displacement in the tests is octal (`tests/nd100/00_return_zero.expected`: `.word 017`); the CPU manual cited by the docs uses octal opcodes (`old/nd100-byte-challenges.md:110-211`). |
| "fast, elegant" | CUT or ASK | Opinion with no benchmark in the record. |
| "utterly uninterested in the conventions that C grew up with" | KEEP as voice | Supported by chapter 3 of the technical status (accumulator-bound arithmetic, word addressing, 8-bit displacements). |
| "Norsk Data wrote its operating system in NORD PL and its applications in PLANC" | REWORD | NPL: "It shipped as a standard component of the operating system Sintran III ... the core and file system of which are written in NPL" (https://en.wikipedia.org/wiki/Nord_Programming_Language). PLANC: "the system language of Norsk Data" (Norsk Data article); compilers for "Nord-10 minicomputers and ND-500" (https://en.wikipedia.org/wiki/PLANC). "Applications in PLANC" is not what the sources say; write "SINTRAN III's core is in NPL; PLANC was the company's own system language". |
| "C came to the ND world late, as a guest" | CUT or ASK | Nothing in this tree. Ronny's other projects mention an ND C compiler for the ND-500 (outside this record); if Ronny can source it, it belongs in the background chapter. |
| "never meant to see a byte" / "quietly refusing to admit that bytes exist" | REWORD | Wrong as stated: the ND-100 has byte instructions `LBYT`, `SBYT`, `MOVB`, `MOVBF`, `BFILL` (`old/nd100-byte-challenges.md:104-244`). What is true: memory is addressed in words, a byte is reached only through the T:X register pair, and no addressing mode names a byte. That is the crux, and it is stronger than the joke. |
| "A pointer is a word number" | KEEP | `arch/nd100/macdefs.h:48` (`SZPOINT`: 16 bits except `char *`). |
| "C insists that a char * can point at any individual character ... sizeof(char) is 1" | KEEP | `macdefs.h:39` (`SZCHAR 8`), `old/nd100-byte-challenges.md:703-709`. |
| "The tool chosen for the job was PCC, Stephen Johnson's Portable C Compiler" | KEEP | "written by Stephen C. Johnson of Bell Labs in the mid-1970s" (Wikipedia PCC). The starting point here is Anders Magnusson's 1.2.0.DEVEL (`configure.ac:5`); "Anders Magnusson and Peter A Jonsson restarted development of pcc in 2007". |
| "by the start of the 1980s most C compilers in existence were derived from it" | KEEP | "at the beginning of the 1980s, the majority of C compilers were based on it" (same article). |
| "It was written to be retargeted. That is the whole point of the P" | KEEP | Name of the compiler; `arch/` holds 21 targets (`git ls-tree 1a066c6 arch/`). |
| "Choosing it was not nostalgia; it was the correct engineering decision, because PCC is small enough ... and because 2.11BSD already expects to be built by exactly this compiler" | CUT or ASK | The record does not say why PCC was chosen (open question 1). What the record shows: ragge had already written a skeleton in 2021-2023 (`$Id$` lines), and 2.11BSD's PDP-11 compiler is a pcc descendant (Wikipedia: BSD shipped pcc until 4.4BSD). Ronny can state the reason in the first person if it is Ronny's. |
| "a machine from Østensjøveien" | CUT or ASK | No source found. Wikipedia names Oslo only; a search turns up Skullerud (Olaf Helsets vei) and Gamle Enebakkvei 61 as Norsk Data addresses, not Østensjøveien. Ronny can supply the source. |
| "counting in words" | KEEP | `macdefs.h:93` (`WORD_ADDRESSED`). |

Proposed use: keep the chapter's shape and voice, drop the four CUT items,
reword the four REWORD items as above, and attribute the opening sentence to
Ronny if Ronny confirms it. The rewritten chapter will be produced in step 2
after the timeline above has been corrected.


---

## 13. Corrections received from the port session (2026-09-18)

- Section 7, **BSD** 07-10 row: the 92/120 figure (`bsd:0d5c45a6`) was a
  contaminated multi-boot run. The board went 79 (`bsd:968b5d7e`), 91 after
  the disk-isolation fix on 07-11 (`bsd:9dbe22cf`), 100 on 07-18
  (`bsd:f91b8fa5`), 107 with zero RED on 07-19 (`bsd:373b2485`), declared the
  ceiling on 07-20 (`bsd:86104ff9`).
- Section 5, 05-06 row: "4 months" is the report's own claim
  (`docs/toolchain-bugs/fixed/pcc-bug-char-absaddr-bss-shadow.md` in the port);
  the port's git shows the chase on 2026-05-06 only (`bsd:ba6207ba`).
- Section 0: the planning commit `969ddd3` (2025-10-10) says "Anders is
  developing ND-100 backend".
- Section 9: the 94 charptr diffs are no longer referenced by the port's
  userland Makefile; add `typedef int caddr_t`, `malloc`/`sbrk` returning
  `int`, three extra user-stack words per syscall in `trap.c`,
  `kern_loadword`/`kern_storeword`, `getc` to `fgetc`, stak alignment, 30
  manual kernel diffs.
- Section 11, question 5 (hardware): only `nd100x`; the one statement about
  the real machine is `bsd:85b980e1` (74 MB Winchester).
- Request dates for the frame changes: Change #064 03-26, `_ovno` slot 04-19,
  re-entrant frames 05-16, far-access fences 05-17, `_ovno` to B-6 05-23.
