# PCC ND-100 Backend: Technical Status (as of 2026-09-18)

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


Snapshot at commit `2f48fd1` (branch `doc-update`). Every statement is tagged:

- **[F]** verified fact read from source, tests, or git;
- **[I]** interpretation supported by the cited evidence;
- **[U]** uncertain or contradicted;
- **[M]** missing evidence.

Nothing was compiled or run to produce this document; "works" means a test
exists in `tests/nd100/` with no `.xfail` marker and the last recorded suite
run (`docs/old/worklog-2026-07-20.md:59`, 2026-07-20) reported 842/842 at run
level on the `nd100x` emulator. Paths are relative to the repository root.

---

## 1. Toolchain and build

| Item | Status | Evidence |
|------|--------|----------|
| Base | PCC 1.2.0.DEVEL, upstream snapshot 2023-10-17 | `configure.ac:5`, `DATESTAMP` [F] |
| Target triple | `nd100-nd-bsd` (`targmach=nd100`, `abi=aout`, stabs on, `wchar_t` USHORT, C++ frontend excluded) | `configure.ac:41-44,687` [F] |
| Binaries built | `cc/cc/nd100-nd-bsd-cc`, `cc/cpp/nd100-nd-bsd-cpp`, `cc/ccom/nd100-nd-bsd-ccom`, `cc/ccom/nd100-nd-bsd-cc2` | `.gitignore`, `cc/ccom/Makefile.in` [F] |
| Pipeline | cpp -> ccom (pass 1 + pass 2 in one process) -> cc2 peephole -> `nd100-as` -> `nd100-ld` -> `nd100x` | `tests/nd100/run_tests.sh`, `README.md` [F] |
| Machine-independent files modified | 24 files, 473 insertions since import (`cgram.y` +120, `softfloat.c` +113, `trees.c`, `init.c`, `pftn.c`, `mip/match.c` +32, `mip/regs.c` 2 lines, `mip/reader.c`, `cpp.c`) | `git diff --stat 1a066c6 HEAD -- mip cc common` [F] |
| Host builds | Linux (gcc 11) and macOS (clang) supported; generated Makefiles untracked | `c1f081f`, `0492b7a`, `3133d38` [F] |
| Documentation build | `make docs` runs `tools/pcc-docgen.c` then `tools/build-pdf.sh` (pandoc, xelatex, mermaid-cli) | `Makefile.in:46-55` [F] |
| External tools required for run-level tests | `norsk_data/nd100-as:nd100-as`, `nd100-tools:nd100-ld/nd100-ld`, `nd100x:build/bin/nd100x`, `nd100-tools:nd100-libc` | `run_tests.sh:41-46` [F]. README, the old project notes and the test guide name the assembler `as`; only `nd100-as` exists [F] |

## 2. Data model and ABI

| Item | Value | Evidence |
|------|-------|----------|
| `char` | 8 bits (`SZCHAR 8`), plain `char` unsigned under `-xuchar` (the default flag used by every test) | `arch/nd100/macdefs.h:39`; `run_tests.sh` [F] |
| `short`, `int` | 16 bits; word addressed | `macdefs.h:40-41,93` [F] |
| `long` | 32 bits in a register pair (AD or TX), MSW at the lower address | `macdefs.h:45`; `arch/nd100/README` [F] |
| `long long` | `SZLONGLONG 64` is defined and `ninval()` can emit 64-bit constants, but `table.c` has no `TLONGLONG` template | `macdefs.h:47`; `grep -c TLONGLONG arch/nd100/table.c` = 0 [F]; arithmetic on `long long` is therefore unsupported [I] |
| `float`, `double`, `long double` | all 48 bits, the hardware FPP format (sign + 15-bit exponent biased 16384 in T, 32-bit mantissa in A:D) | `macdefs.h:42-43`; `common/softfloat.h:139-148`; `docs/old/nd100-floating-point-plan.md:25-37` [F] |
| Pointers | 16-bit word address, except `char *` / `unsigned char *` which are 32 bits: T (or A) = word address, X (or D) = byte index | `macdefs.h:48` [F] |
| `char *` argument passing | two words in the argument area, T then X | `docs/pcc-nd100-backend/11-charptr.md`; `tests/nd100/85_char_ptr_arg.expected` (`stt ,b -18; stx ,b -17`) [F] |
| `char *` return | A = word address, D = byte index | the old project notes "Important: char* is 2 words"; `arch/nd100/code.c` `mycallspec()` [F] |
| Struct char packing | `ALCHAR 8`: consecutive `char` members pack two per word (PDP-11 layout) since 2026-05-25; this was an ABI break | `macdefs.h:59`; `5849ad3` [F] |
| Struct by value | passed by copy (Fix 28), returned through a hidden first argument (Fix 40) | `4d5cdf4`, `d5b5f0c` [F] |
| Endianness declared | `TARGET_BE` | `macdefs.h:99` [F] |

## 3. Registers and register allocation

| Item | Status | Evidence |
|------|--------|----------|
| Classes | CLASSA: A, D, T, X (4 single registers); CLASSB: AD, TX (2 pairs); CLASSC: ADT (1 triple for FP) | `macdefs.h:145-166`; `09-registers.md` [F] |
| Strategy | present the registers to PCC as general purpose, emit COPY instructions freely, remove redundancy in cc2 | `docs/pcc-nd100-backend/14-regstrategy.md`; `docs/old/nd100-codegen-strategy.md:69-108` [F] |
| Pressure reducer | `classb_reduce()` in pass 1 with six levels (charptr arithmetic, charptr comparison, ASSIGN to charptr member, char ASSIGN with two byte derefs, `|=` patterns, AND/OR of two derefs); `spill_to_temp()` keeps extractions inline inside loop conditions | `arch/nd100/local.c:1931-2300+,1833`; `cc/ccom/cgram.y:1071-1075` (`in_loop_cond`) [F] |
| Known consequence | the reducer has caused three loop-hoisting bugs (#114, #119, #120) and one evaluation-order bug (#118); all fixed, all guarded by tests 775, 801, 803-809, 813-815 | `docs/pcc-bug-118..120*.md`, `docs/old/worklog-2026-05-31.md` [F] |
| `register` variables | supported; `register char` is deliberately not kept in a register (`cisreg()` returns 0 for CHAR/UCHAR since #115A) | `7545850` [F] |
| COLORMAP | custom feasibility test in `arch/nd100/local2.c:3031`; "cannot color graph" was the dominant failure mode of March 2026 (15 commits on 2026-03-15 alone) | `git log --since=2026-03-15 --until=2026-03-16` [F] |

## 4. Stack frame and calling convention

| Item | Value | Evidence |
|------|-------|----------|
| Frame pointer | B; there is no hardware stack pointer register in use | `lib/nd100/csav.s` header [F] |
| Prologue | `ldt [.word NNN]; copy sl da; jpl i [.word csav ]; .word NNN; jmp Lfence; Lfence:` | `arch/nd100/local2.c:270-284`; `tests/nd100/00_return_zero.expected` [F] |
| `csav` | `callee_B = old_B - caller_NNN - 3`; stores old B at B+0, return address at B+1, own NNN at B-1; NNN taken from T (P-relative load, safe under split I/D) | `lib/nd100/csav.s` [F] |
| `cret` / `fcret` | restore via B+0/B+1; `fcret` preserves TAD for FP returns | `lib/nd100/cret.s`, `fcret.s`; `local2.c:293-314` [F] |
| Reserved header | 6 words: B-1 NNN, B-2 pad (absorbs `STD ,B -3`), B-3..B-5 far-access scratch, B-6 `_ovno` (kernel overlay number); first local at B-7 | `macdefs.h:100` (`AUTOINIT 96`) [F] |
| Frame size | `NNN = p2maxautooff + max(maxargsz, 8)`, minimum 14, no upper clamp; runtime helpers use the 8-word area at `stkcallpos = -(NNN+1)` | `local2.c:104-116,244-258` [F] |
| Arguments | at B+2 upward (`ARGINIT 32`); outgoing arguments staged at `stkcallpos` | `macdefs.h:101`; `10_add.expected` (`sta ,b -16`, `sta ,b -17` before `jpl`) [F] |
| Large frames (NNN > 127) | stay on the stack; far locals reached through `op i ,b -3` after a preamble that computes the address (6-8 instructions per access, plus a literal fence); re-entrant | `docs/old/nd100-large-frames.md:21-204`; `tests/nd100/713_large_frame_reentrant.expected:32-66` [F] |
| Stale doc statements | `docs/old/nd100-large-frames.md:234` still lists `MIN_NNN 62` (removed `e69fec8`); `docs/old/nd100-stack-frames.md` still proposes an `_sp`-based csav and says csav/cret do not exist | inventory rows [F] |

## 5. Byte addressing and char pointers

| Item | Status | Evidence |
|------|--------|----------|
| Byte access | `lbyt`/`sbyt` with T = word address, X = byte index; `word = T + X/2, byte = X & 1` | `docs/old/worklog-2026-05-23.md:89-91` (verified against the emulator source there) [F] |
| Pointer arithmetic | every `char *` plus/minus goes through `cptr_add`/`cptr_sub` (`lib/nd100/`), which avoid the `T*2` overflow; static initialisers `sym + N` split into word/byte parts at compile time | `5cd69c4`, `fffd6c2`; `85_char_ptr_arg.expected` [F] |
| Comparison | `twolcomp()` word-by-word for two register operands; `chpcomp()` (zzzcode Zu) when one operand stays in memory, because only one TX pair exists | `local2.c:421,577`; `c1fcf5b` [F] |
| `(int)charptr` | yields the byte address `T*2 + X` (since Bug #098, 2026-04-08); the reverse cast is a hard error by default (`Wcharptr_cast`, `mip/manifest.h:405`) | `675b73f`, `53b2974` [F] |
| Cast escape hatch | `-Wno-error=charptr-cast` was removed from every test on 2026-06-12; whether the compiler still honours the flag was not checked | `8ebfe34` [F]; flag behaviour [U] |
| Code quality | a store into a local `char` array element at a constant index is emitted as a run of `rdcr dt; rinc dx` pairs (16 pairs in `85_char_ptr_arg.expected:73-105`) rather than a single adjusted `sbyt` | `.expected` file [F]; no fix or plan recorded [M] |
| char-aligned nested structs | `offcon()` returns a byte offset when the aggregate is char-aligned (#126); whole-struct copy to a non-zero byte offset lowers to a ~48-instruction byte loop (#127) | `e30bc1e`, `f10b6e5`; `docs/old/nd100-assembler-fixes.md:2685-2770` [F] |

## 6. Long integers, structures, floating point

| Item | Status | Evidence |
|------|--------|----------|
| `long` add/sub/shift/compare/mul/div/mod | templates plus helpers `__lmul`, `__ldiv`, `__lrem` (shared 32/32 shift-subtract core since #125), `__llsh`, `__lrsh`, `__lursh` | `table.c:1500-1593`; `lib/nd100/__ldiv.s` [F] |
| `unsigned long` `/` | uses the signed `__ldiv` template (`TLONG\|TULONG` on both operands) | `table.c:1509-1516` [F]; result for values with bit 31 set is therefore unverified [U] |
| `unsigned long` `%` | rewritten in pass 1 to a call of `ulmod` | `arch/nd100/local.c:945-957` [F]; no `ulmod` exists in `lib/nd100/`, and none was found under `nd100-tools:nd100-libc/src` [F]; who provides it is unknown [M] |
| Long unary minus | fixed (#123 `cld`, #124 register substitution) | `c634bdb` [F] |
| Struct assignment | STASG via zzzcodes Zn/ZU/Zk/ZV/ZW; through pointers (#101, #102/#103), chain assignment (#100), member through pointer (#103) all fixed | `13dd6f8`, `3f13346`, `0e09b31` [F] |
| Struct copy with computed index (`d[j+1] = d[j]`) | reported as not fixed on 2026-06-12 | `git:pcc-bug-120-loop-index-hoist-message.md:47-52` [F]; no later evidence [M] |
| Floating point | hardware FPP: load/store, add/sub/mul/div, negate, all six comparisons, int/long to double (`nlz`, Zm), double to int/long (`dtofix()`, piecewise `dnz`), FP arguments (Zp) and returns (`fcret`) | `fe962f1`, `e0fb42f`; `04-templates.md` SCONV/FP sections; tests 350-368, 391-392, 434-435, 606, 847 [F] |
| FP constants | emitted as three `.word` values; the two `dtofix` scaling constants are emitted once per file by `ejobcode()` | `350_fp_sub.expected:2-16`; `docs/old/worklog-2026-07-20.md:96-107` [F] |
| FP register pressure | only one CLASSC triple exists; mixed-type FP expressions extract the converted operand to a TEMP | `8d81373` [F] |
| Bit fields, inline asm, function pointers, switch, enums, unions | tests exist and carry no `.xfail` (`107_bitfield`, `96_inline_asm`, `106_func_ptr`, `102_switch_complex`, `142_enum_explicit`, `76_union_basic`) | `tests/nd100/` [F] |

## 7. Assembler, linker, runtime, library

| Item | Status | Evidence |
|------|--------|----------|
| Assembly syntax | ND-100 mnemonics with `,b N` / `,x N` / `i [.word sym]` addressing; literal pool dumped by the assembler after a non-skip-preceded `jmp`; the compiler inserts "fence" jumps where a literal must be flushed and cc2 removes the redundant ones | `docs/old/nd100-codegen-strategy.md:1030-1107`; `cc2/cc2.nd100.c` `optfence`/`optinsfence` [F] |
| Branch range | every jump is `jmp i [.word L]` so functions of any size assemble (8-bit displacement limit) | `05310aa` [F] |
| Object format | a.out16 via `nd100-as -u`; `.file` directives from cpp must be stripped before assembling | `README.md`; the old project notes [F] |
| Runtime library | 17 `.s` files in `lib/nd100/` (crt0, csav, cret, fcret, 6 shift helpers, `__lmul`/`__ldiv`/`__lrem`, `cptr_add`/`cptr_sub`/`cptr_norm`/`cptr_diff`); not built by the top-level make; `lib/nd100/Makefile` lists only 10 of them and hard-codes the assembler by `$(HOME)` path | `ls lib/nd100`; `lib/nd100/Makefile` [F] |
| libc | external `nd100-libc` provides stdio/string/stdlib/ctype and its own copies of the CRT objects; run-level tests link against it via `.linklibs` (82 tests) | the old project notes; `ls tests/nd100/*.linklibs \| wc -l` [F] |
| Split I/D | prologue reads NNN via P-relative `ldt` (I-space); far-access preambles carry literal fences so absolute-mode loads do not read D-space under PTM=1 | `f0e9964`, `724cf78` [F] |
| Assembler fixes attributed to this project | Fixes 1-6 and 39 in `docs/old/nd100-assembler-fixes.md`; the `.byte` flush fix (nd100-as `4997dfc`) | fixes log; `docs/old/worklog-2026-03.md:5-13` [F]; the assembler's own log is external (`norsk_data/nd100-as:ASSEMBLER-FIXES.md`) |

## 8. Testing

| Item | Status | Evidence |
|------|--------|----------|
| Suite | 842 C files (`00_return_zero` to `847_double_to_long_32bit` plus named tests such as `menu_test`, `loop_test*`, `ulong_negate`); 403 `.rc`, 464 `.preprocess`, 82 `.linklibs`, 2 `.input`, 7 `.compile_fail`, 0 `.xfail` | `ls tests/nd100` [F] |
| Levels | compile (diff against `.expected`), assemble, run (exit code on `nd100x`) | `run_tests.sh:16-20` [F] |
| Last recorded result | 842 PASS, 0 FAIL, 0 XFAIL at run level, 2026-07-20 | `docs/old/worklog-2026-07-20.md:59,113` [F]; not re-run here [U] |
| Negative tests | 7 `.compile_fail` markers, all for the `char *` cast error | `ls tests/nd100/*.compile_fail` [F] |
| Regression discipline | every fix since March adds numbered tests; `.expected` regenerated after frame-layout changes (475 on 03-26, 708 on 05-16, 734 on 05-24, ~74 on 06-12) | commit messages [F] |
| Known gap | failing shapes of the char-aligned struct copy regression were deliberately kept out of the suite "to preserve the zero-XFAIL goal" | `docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md:101-107` [F] |
| Stress and integration | `menu_test` (530 lines, exit 21); 11 preprocessed BSD userland programs compile (crypt, df, fgrep, iostat, ls, od, savecore, shutdown, sort, spline, tar); reduced reproducers 370-389 | `8d81373`; `tests/nd100/370-389_*` [F] |
| Execution environment | `nd100x` emulator only; no evidence of physical hardware runs | evidence index section 8 [F] |

## 9. Demonstrated capability outside this repository (external, not re-verified)

The 2.11BSD port that consumes this compiler reports, as of 2026-06-12: kernel
boots to a shell prompt; 119 userland programs compile with zero compiler or
link failures; at least eight programs (echo, ls, pwd, df, who, ps, sync,
hostname) run via fork/exec; a 4100-operation fork/exec soak test passes.
Source: `bsd211_481:docs/PORT-STATUS.md` (external, committed
2026-07-03). Later port-side fixes in this repository (#128 pr, #130/#131 awk,
sort, ptx; m4 and spell for the two-global comparison) show programs beyond
those eight were being run by July 2026 (`docs/pcc-bug-128..131*.md`,
`c1fcf5b`). [F for what the documents say; U for current state]

## 10. Open defects and limitations (compiler side)

| # | Item | Last evidence | Status |
|---|------|---------------|--------|
| 1 | Char-aligned struct copy whose source is at a non-zero byte offset (by-value parameter, pointer member, function return) miscompiles; local char-aligned structs are laid out at word-aligned slots while `&`-based access uses true byte offsets | `docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md`, `docs/HANDOFF-charstruct-copy.md` (2026-06-26) | OPEN [F]; no later commit [M] |
| 2 | Signed `char` dereference template emits an invalid instruction (`bskp zro 070 <reg>`); unreachable under `-xuchar` | `docs/old/pcc-bug-121-char-truncate.md:74-77` | OPEN [F] |
| 3 | Struct array element copy with a computed index (`d[j+1] = d[j]`) | `git:pcc-bug-120-loop-index-hoist-message.md:47-52` | OPEN [F] |
| 4 | Taking the address of an odd-offset nested char struct and using it as a word pointer is unrepresentable | `git:pcc-bug-126-nested-char-struct-odd-offset-message.md:51-55` | limitation [F] |
| 5 | `unsigned long %` calls `ulmod`, which is not provided in this repository; `unsigned long /` uses the signed helper | `arch/nd100/local.c:945-957`; `table.c:1509` | [U] |
| 6 | `long long` arithmetic has no templates | `table.c` | limitation [I] |
| 7 | Store to a local char array element expands to a long `rdcr/rinc` run | `85_char_ptr_arg.expected` | code quality [F] |
| 8 | The qsort crash reported 2026-06-06 was never closed on the compiler side ("send us the actual qsort.c") | `docs/old/pcc-bug-115-register-char-spill-message.md:73-76` | [U] |
| 9 | cc2 improvement plan (std/ldd forwarding, copy chains) not started | `pcc-optimize-plan.md`; `cc2/cc2.nd100.c` | not started [F] |
| 10 | Direct self-recursion with a large frame was rejected under the static spill; the re-entrant mechanism removed that restriction, but no test named for recursion + NNN > 127 was found | `06043b5`, `0d538ab` | [U] |
| 11 | Port-side open reports as of the external index (`PCC-BUG-STATUS.md`, audited 2026-05-13): COLORMAP in `tbl/t5.c`, `getdiskbyname()` "op U*", nested-scope slot reuse, register struct pointer loop. Whether the last two were fixed by tests 520-521/7283c3f is not recorded there | external | [U] |

## 11. Documentation status in one paragraph

The generated backend reference is current except for the spill chapter's
hand-written prose (still describes the removed static `_ovf`). The large-frames
document is current except for `MIN_NNN` and its test count. The fix log stops
being the per-fix record after Fix #61 for most fixes; the work logs and commit
messages carry the rest. The seven February design documents, the March XFAIL
and long-support documents, and the Fix #41/#42 documents describe earlier
states and several of them contain conclusions later disproved. README and
the old project notes quote March/May figures. See `docs/documentation-inventory.md` for
every file and `docs/documentation-cleanup-plan.md` for the proposed actions.
