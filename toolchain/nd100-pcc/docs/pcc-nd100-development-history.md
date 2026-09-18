# The ND-100 Backend of the Portable C Compiler: An Evidence-Based Development History

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


Prepared 2026-09-18 from the contents of this repository at commit `2f48fd1`.
Companion files: `docs/pcc-nd100-timeline.md` (dated event table),
`docs/pcc-nd100-evidence-index.md` (sources and their reliability),
`docs/pcc-nd100-technical-status.md` (current capabilities and defects),
`docs/documentation-inventory.md` (every document classified).

Evidence tags used throughout: **[F]** verified fact, **[I]** interpretation
supported by evidence, **[U]** uncertain or contradicted, **[M]** missing.
Commits are cited by short hash; documents as `docs/<file>:<line>`. Paths are
relative to the repository root; items outside the repository are marked
external.

---

## 1. Abstract

Between 2026-02-12 and 2026-07-20 a skeleton backend for the Norsk Data ND-100
minicomputer in the Portable C Compiler (PCC 1.2.0.DEVEL) was turned into a
cross-compiler that compiles the userland and kernel of a 2.11BSD port. The
skeleton (six files, 2,710 lines, 94 code-generation templates) was written by
Anders Magnusson between 2021 and 2023 and delivered as a tarball; the port
work added 336 commits, grew the backend to 9,000 lines and 215 templates, added
a 17-file assembly runtime, a 1,022-line peephole optimiser, a documentation
generator, and an 842-program regression suite that runs on the `nd100x`
emulator. The central technical problems were (a) a register file in which
arithmetic is bound to one accumulator and byte access to one register pair,
(b) a word-addressed memory that forces `char *` to be a two-word value, (c) an
8-bit signed displacement that limits direct stack frames to 127 words, and (d)
an assembler literal-pool mechanism that constrains where constants may be
placed. The record shows 127 numbered fixes in the fix log plus roughly 60
further fixes recorded only in work logs and commit messages, four documented
regressions caused by earlier fixes, several disproved root-cause theories, one
design direction (16-bit encoded byte pointers) that was analysed at length and
never adopted, and one regression that is recorded as open. All results were
obtained on an emulator; no evidence of execution on physical hardware exists in
the repository.

## 2. Historical and technical background

The ND-100 is a 16-bit, word-addressed minicomputer family sold by Norsk Data
in the late 1970s and 1980s (`README.md:6-11`; `docs/old/nd100-pcc-project-story.md:44-64`).
PCC is Stephen Johnson's Portable C Compiler as maintained by Anders Magnusson
("ragge"), a two-pass compiler whose second pass is driven by a table of
templates per target (the old project notes "Architecture"; `docs/pcc-nd100-backend/02-two-pass.md`).
This repository is a fork of ragge's CVS tree: `CVS/Root` names
`pcc.ludd.ltu.se:/cvsroot`, `DATESTAMP` reads `20231017`, and `configure.ac:5`
declares version `1.2.0.DEVEL` [F].

The project sits inside a larger effort to run 2.11BSD on the ND-100. The
compiler is one of five components handled by separate "teams" (compiler,
kernel, userland, linker, assembler), and much of the documentation consists of
messages between them (`docs/ai-chat.md:3-4`; `docs/old/nd100-pcc-project-story.md:27-29,525-546`) [F].
Those messages and the work logs describe the sessions as AI-assisted
(`docs/ai-chat.md:4`; `docs/fix-42-ldd-bug.md:104`; commit `05310aa` trailer) [F].
Why the port was started and who requested it is not recorded here [M].

## 3. ND-100 architectural constraints

The constraints below are the ones the backend had to solve; each is stated in
at least one design document and confirmed by the code that addresses it.

1. **Accumulator-bound arithmetic.** Add, subtract, multiply, divide and shifts
   operate on A (with D as the low half of a pair); indexing uses B or X; byte
   instructions use the T:X pair; the floating-point accumulator is T:A:D
   (`docs/old/nd100-codegen-strategy.md:112-215`; `arch/nd100/macdefs.h:145-166`) [F].
   PCC's allocator assumes registers are interchangeable within a class.
2. **Word addressing.** Memory is addressed in 16-bit words. `LBYT`/`SBYT`
   compute `word = T + X/2, byte = X & 1` (`docs/old/worklog-2026-05-23.md:89-91`) [F].
   A `char *` therefore needs more than 16 bits.
3. **8-bit signed displacement.** `,b N` and `,x N` addressing reach only
   -128..+127 words from the base register (`docs/old/nd100-large-frames.md:3-9`) [F].
4. **No stack pointer register.** Subroutine linkage is `JPL` (link in L) and
   `EXIT`; frames are built in software with B as frame pointer
   (`lib/nd100/csav.s` header; `docs/old/nd100-stack-frames.md:26-29`) [F].
5. **Literal pool by the assembler.** Constants written as `[.word N]` are
   collected by the assembler and dumped after a `jmp` that is not preceded by a
   skip; a literal must be within 128 words of its use, so the compiler must
   emit "fence" jumps (`docs/old/nd100-codegen-strategy.md:1030-1107`; `05310aa`) [F].
6. **Multi-word instructions.** `STD`/`LDD` move A and D, `STF`/`LDF` move
   T, A and D; a single-register store of D does not exist
   (`docs/old/nd100-assembler-fixes.md:2001-2043`) [F].
7. **Split instruction/data spaces.** Under the 0411 memory mode with PTM=1,
   P-relative loads read instruction space while X-relative and absolute
   loads read data space; this changed the prologue and the far-access code
   (`f0e9964`; `724cf78`) [F].
8. **Signed 8-bit immediates.** `SAA 0377` sign-extends, so the obvious
   byte mask loads 0xFFFF (`docs/old/pcc-bug-121-char-truncate.md:19-35`) [F].
9. **Sixteen-bit `DNZ`.** Float-to-integer conversion produces a single 16-bit
   result and raises an error indicator on overflow
   (`docs/old/worklog-2026-07-20.md:14-27`) [F].

## 4. PCC architecture and the original codebase

PCC compiles in two passes inside one process (`ccom`): pass 1 parses and
builds trees (`cc/ccom/cgram.y`, `trees.c`, `pftn.c`), calling the target's
`clocal()` for local rewrites; pass 2 (`mip/`) matches trees against the
target's `table.c` templates, allocates registers with a graph-colouring
allocator, and emits assembly through `zzzcode()` escape handlers in
`local2.c` (`docs/pcc-nd100-backend/02-two-pass.md`, `03-matching.md`) [F].

The skeleton at import (`1a066c6`) contained: `macdefs.h` (182 lines; already
`SZPOINT` 32 for `char *`, `SZFLOAT`=48, `WORD_ADDRESSED`, `ALCHAR 8`,
`AUTOINIT 0`), `table.c` (680 lines, 94 entries), `local2.c` (886 lines, 19
zzzcode letters, `twolcomp()` and `COLORMAP()` already present), `local.c`
(470), `code.c` (331), `order.c` (161), a 6-line `README` about the AD/TX pairs,
and `cc2/cc2.nd100.c` (533 lines) cloned from the Nova optimiser
(`$Id: cc2.nova.c,v 1.2 2021/12/18`) [F]. The prologue already used the
`csav`/`cret` convention with the frame size in an inline `.word` after the
call (`git show 1a066c6:arch/nd100/local2.c` lines 48-62) [F]. There were no
tests, no runtime, no documentation. The `$Id$` lines date the skeleton's own
revisions from 2021-11-21 to 2023-08-20 [F]; the tarball `arch/nd100.tgz` is
timestamped 2026-02-12 and is byte-identical to the committed files [F]. That
the skeleton was developed privately over two years and handed over on that
date is an interpretation of these facts [I].

Other backends consulted as references, according to the documents: the Nova
backend for byte pointers and `csav` (`docs/old/nd100-byte-challenges.md:511-549,833`),
the pdp11 backend for `ninval()` (`arch/nd100/BUGS.md`), and the pdp10
backend for `setbin()` (`docs/old/nd100-assembler-fixes.md:1044-1046`) [F].

## 5. Sources and reconstruction methodology

The reconstruction used only material on this machine: the git history (336
commits, one author, no tags, one merge), the 71 files under `docs/`, five
documentation-like files at the repository root, the source tree at `2f48fd1`,
the test suite and its `.expected` files, and, for external context only, the
headers of the 2.11BSD port's bug index and status file
(`bsd211_481:tools/PCC-BUG-INDEX.md`, `docs/PORT-STATUS.md`, external).

Every document was read in full and its claims were compared with the code
(`grep`, `git show`, `git log -G`) and with the other documents. Where
documents disagree, the disagreement is reported and the better-supported
source named. Nothing was compiled or executed: test counts are those written
in commit messages and logs at the time. Bug numbers are quoted as written in
each source; the three coexisting numbering systems are explained in
`docs/pcc-nd100-evidence-index.md` section 6.

Limits of the method: the skeleton's pre-2026 history is visible only through
`$Id$` lines; the port teams' original bug reports are external; the March
correspondence log is undated for 42 of its 50 messages and not in
chronological order; and several fixes (#62-#76, #81-#87, #91-#105, #107-#121)
have no entry in the fix log and are known only from commits and work logs.

## 6. Initial state of the port

The earliest dated status is the addendum of 2026-02-13 in
`docs/old/nd100-compiler-challenges.md:1272-1461`: 110 tests passing at compile and
assemble level, 10 validation tests at run level; char locals "worked around,
NOT FIXED"; struct-by-value arguments and struct return XFAIL; long comparisons
incomplete; bit fields, unsigned long division, floating point, `alloca`,
inline-asm operands and builtins missing [F]. The same document's appendix lists
seven `!!!!` markers left in the skeleton's `table.c` [F].

Six assembler bugs were found on the first day of assembling compiler output
(Fixes 1-6: a double free, a SEGV, two operand-parsing rejections, two missing
mnemonics) because "every PCC-generated function triggers the delay mechanism"
of the assembler (`docs/old/nd100-assembler-fixes.md:5-10`) [F].

The first substantive commit, `4e172a0` (2026-02-14), introduced a fixed
62-word frame to stop argument corruption caused by caller/callee frame-size
mismatch, added templates for division, modulo, shifts, comparisons, globals
and long add/sub, created `lib/nd100/` (crt0, csav, cret, cptr_sub, three shift
helpers), and committed a 112-test suite (110 pass, 2 XFAIL) [F]. The same day
`ALCHAR` was raised from 8 to 16 so that each `char` local occupied a full word
(`bbf1b82`) [F].

## 7. Chronological development timeline

The full dated table is `docs/pcc-nd100-timeline.md`. The phases, with commit
counts from `git log`:

| Phase | Dates | Commits | Character |
|-------|-------|---------|-----------|
| Bring-up | 02-12 to 02-19 | 23 | frames, byte stores, struct args/return, branch relaxation, cc2, first documents; 122/122 tests by 02-17 |
| Loops and long support | 03-07 to 03-11 | ~60 | Fix #41-#63; the XFAIL campaign; two days on 32-bit long comparisons |
| Register pressure and BSD userland | 03-12 to 03-31 | ~120 | `classb_reduce`, variable frames, static spill, floating point, "all 11 BSD programs compile" (03-16), docgen, split I/D |
| Hardening against the port | 04-01 to 04-22 | 48 | bugs #094-#109, `(int)charptr` semantics, STASG family, cast hard error, 627 tests |
| Frame rework | 04-29 to 05-31 | 52 | re-entrant large frames, AUTOINIT 80/96, ALCHAR back to 8 (ABI break), MIN_NNN removed, 770 tests |
| Loop hoisting and char structs | 06-06 to 06-26 | 20 | #115-#127, three hoisting regressions, char-aligned struct fixes, one open regression |
| Last fixes | 07-16 to 07-20 | 11 | global `char *` comparison, `pr` store-back, `(long)double` and its regression; 842 tests |
| Documentation | 09-11 to 09-18 | 3 | README links, `make help`, regenerated reference |

March 2026 alone holds 179 of the 336 commits [F].

## 8. Backend architecture and porting strategy

The adopted strategy is stated in `docs/old/nd100-codegen-strategy.md:69-108` and
restated in the generated `docs/pcc-nd100-backend/14-regstrategy.md`: present
A, D, T, X to PCC as if they were general purpose, let templates emit `copy`
instructions freely to move values into the register an instruction needs, and
remove the redundant copies and stores afterwards in cc2 [F]. Register classes
are CLASSA (A, D, T, X), CLASSB (pairs AD and TX) and CLASSC (the ADT triple);
`ROVERLAP` declares that the pairs overlap the singles, and a custom
`COLORMAP()` in `arch/nd100/local2.c:3031` decides whether a demand is
colourable [F].

Two compensating mechanisms grew around this strategy:

- **Pass-1 rewriting in `clocal()`.** Because only one TX pair and one AD pair
  exist, expressions that need two byte pointers plus an accumulator cannot be
  coloured. `classb_reduce()` (`arch/nd100/local.c:1931`, added `1ac2931`
  2026-03-12) detects six such shapes and moves sub-expressions into
  temporaries [F]. The same file gained special handling for MOD/DIV near
  char pointers (Fix #59), for function calls on the right of char-member
  stores (`has_funccall`, #112), for long-to-char conversions (#78), and for
  char-aligned structs (#126, #127) [F].
- **Template constraints.** Many `NEEDS(...)` clauses pin operands to specific
  registers (`NLEFT(RegA)`, `NRES(RegTX)`, `NEVER(RegD)`); several fixes were
  nothing more than adding a missing constraint (#43, #56, #109, #115B) [F].

The size of these mechanisms is visible in the growth of the two files:
`local.c` 470 to 2,823 lines, `local2.c` 886 to 3,168 lines, against `table.c`
680 to 2,126 [F].

## 9. Code generation and machine description

`table.c` holds 215 entries (2,126 lines, 207 with `@doc` annotations that the
generator turns into headings) covering conversions, comparisons, assignment,
loads, arithmetic, multiply/divide, indirection, calls, arguments, shifts,
logical tests and struct assignment [F]. Forty-eight zzzcode letters in
`local2.c` handle what templates cannot express; the generated
`docs/pcc-nd100-backend/06-zzzcodes.md` lists them. Representative ones:
`ZH`/`ZK` dispatch a pair load/store on AD versus TX; `ZR`/`ZS` load and store
through byte pointers; `Zv` and `Zu` compare char pointers; `ZJ` calls
`twolcomp()` for 32-bit ordered comparisons; `Zq` emits a literal fence;
`ZX`/`Zx` call `dtofix()`; `Zn`/`ZU`/`Zk`/`ZV`/`ZW` copy structures [F].

A minimal function shows the fixed cost of the convention
(`tests/nd100/00_return_zero.c` and its `.expected`):

```c
int
main()
{
	return 0;
}
```

```
	.text
	.globl _main
_main:
	ldt [.word 017 ]
	copy sl da
	jpl i [.word csav ]
	.word 017
	jmp L250
L253:
L249:
L250:
	stz ,b -7		# 0->mem int
	jmp i [.word L251 ]
L251:
	lda ,b -7		# opltype oreg
	jmp i [.word cret ]
```

NNN is 017 (15 words: the 6-word header plus the 8-word helper area plus one
local), the first local is at B-7, the return value is materialised through
memory, and every jump is indirect through a literal [F].

An addition with a call (`tests/nd100/10_add.c`) shows argument staging at
`stkcallpos` and the accumulator-bound add:

```
_add:
	...
	lda ,b 2		# opltype oreg
	ldt ,b 3		# opltype oreg
	radd st da	# opsimp
	sta ,b -7		# reg-mem int
	...
_main:
	...
	saa 04		# opltype char con
	sta ,b -16
	saa 03		# opltype char con
	sta ,b -17
	jpl i [.word _add]
	sta ,b -7		# reg-mem int
```

Arguments are read from B+2 and B+3; the caller stores them at B-17 and B-16
below its own frame, which become the callee's B+2 and B+3 after `csav` [F].

## 10. Registers, calling convention, and stack frames

The convention changed five times; each change is traceable [F]:

| Date | Change | Commit |
|------|--------|--------|
| skeleton | `NNN = p2maxautooff + maxargsz`, `AUTOINIT 0` | `1a066c6` |
| 02-14 | fixed `NNN=62` for every function (mismatch between caller and callee corrupted arguments) | `4e172a0` |
| 03-12 | variable `NNN` stored at B-1, `AUTOINIT 16`; frame briefly 126 | `1c53ebb`, `d179d44` |
| 03-26 | NNN passed in T via P-relative `ldt` for split I/D | `f0e9964` |
| 04-22 | `AUTOINIT 32`: B-2 reserved for the kernel overlay number | `d23deee` |
| 05-16 | `AUTOINIT 80`: B-3..B-5 far-access scratch; no clamp at 127 | `0d538ab` |
| 05-23 | `AUTOINIT 96`: pad at B-2 because `STD ,B -3` writes D into B-2 (173 kernel instances corrupted the overlay number) | `d18f733` |
| 05-31 | `MIN_NNN 62` floor removed; minimum frame 14 words | `e69fec8` |

Today `csav` computes `callee_B = old_B - caller_NNN - 3`, stores the old B and
the return address at B+0/B+1 and its own NNN at B-1 (`lib/nd100/csav.s`) [F].
Runtime helpers that need scratch (`__ldiv`, `__lmul`, `cptr_norm`, `dtofix`)
use the eight words guaranteed at `stkcallpos = -(NNN+1)`; before Fix #106
(2026-05-03) they used fixed slots B-43..B-62 that overlapped locals in large
frames [F].

The May work log records that the 05-23 `AUTOINIT` change was committed to this
repository by the kernel team without prior agreement and was then validated
and kept (`docs/old/worklog-2026-05-23.md:23-40`) [F].

Large frames went through three designs [F]: rejected outright (frame limit
test 275 XFAIL, `1c53ebb`); a static `.bss` overflow area `_ovf` reached by
absolute addressing, with direct self-recursion refused because the area was
shared (`06043b5`, 2026-03-12); and, after the kernel needed re-entrancy across
`sleep`/`wakeup`, indirect B-relative access through a pointer computed into
B-3 (`0d538ab`, 2026-05-16). The last design costs 6-8 instructions per far
access and one literal fence (`docs/old/nd100-large-frames.md:187-204`). Excerpt
from `tests/nd100/713_large_frame_reentrant.expected`:

```
	add [.word 0177567]
	...
	lda i ,b -3		# umul
```

## 11. Byte addressing, character operations, and pointers

`char *` is two words: word address in T (or A), byte index in X (or D)
(`arch/nd100/macdefs.h:48`; `arch/nd100/README`) [F]. Three February documents
analysed alternatives at length, and two of them recommended a 16-bit encoded
byte pointer as the end state (`docs/old/nd100-byte-pointer-strategy.md:416`;
`docs/old/nd100-challenges-explained.md:1531-1539`) [F]. That direction was never
implemented; every later change kept the two-word form and invested instead in
helpers and pressure reduction [F]. The reason is not stated in any document [M].

Consequences that were fixed one by one [F]:

- `cptr_add`/`cptr_sub` originally computed `T*2`, which overflows for word
  addresses at or above 0x8000; rewritten with delta arithmetic (Fix #35,
  2026-02-16). The same overflow was found again in the comparison zzzcode Zv
  and replaced by word-by-word `twolcomp()` (Bug #091, `e28018a`, 2026-03-19).
- All char pointer arithmetic was normalised through the helpers
  (`5cd69c4`, 2026-03-16); static initialisers `sym + N` are split into word
  and byte parts at compile time (`fffd6c2`, 2026-07-16).
- `(int)charptr` originally returned only the word address; since Bug #098
  (2026-04-08) it returns `T*2 + X`, and the reverse cast is a hard error
  (`53b2974`). This changed the meaning of a kernel idiom and caused a boot
  regression that was resolved on the kernel side (`docs/old/worklog-2026-04.md:232-259`).
- Comparing two global char pointers always evaluated false, because both
  loads demanded the single TX pair; a new template keeps one operand in
  memory (`c1fcf5b`, 2026-07-18).
- Char packing: `ALCHAR` went 8, 16, 8. With 16 every `char` member had its own
  word, which produced `.space` padding bugs and layout mismatches with the
  PDP-11 (`bc2d012`; `docs/old/worklog-2026-05-23.md:50-97`); the return to 8 on
  2026-05-25 was an ABI break requiring a full rebuild of libc, kernel and
  userland [F].

The cost of byte access is visible in `tests/nd100/85_char_ptr_arg.expected`:
the loop body `s += p[i]` compiles to a `cptr_add` call, `lbyt`, and an add,
while each `buf[k] = c` store in `main` expands to sixteen `rdcr dt; rinc dx`
pairs before the `sbyt` [F]. No document records a plan to improve the latter [M].

## 12. Long integers, structures, and floating point

**Long integers.** On 2026-03-07 five tests were marked XFAIL for long
comparison and multiply. Two days of work followed (20 commits on 03-08). The
investigation documents of that day attributed the failure to a frontend
transformation of `!=` into a dereference ("op U*"); the fix that shipped
removed two blocks in `cc/ccom/trees.c` that stripped `UMUL` nodes, added eight
SBREG comparison templates constrained to AD/TX, and rewrote `twolcomp()` to
compare the most significant word first (`561da87`; `docs/old/nd100-assembler-fixes.md:1633-1715`)
[F]. Fix #48 the next day added `__lmul.s`, pair-aware `rmove()`, and removed the
temporary `trees.c` hack, clearing all five XFAILs (`2d88fc6`) [F]. Division and
modulo went through three helper versions: two-step RDIV (Fix 54), single-register
rewrite after the discovery that `STD`/`LDD` move two registers (Fix 58), a
halving trick to avoid RDIV overflow (Fix 60), and finally a full 32/32
shift-subtract core after the port found wrong results for negative divisors
(Fix #125, `500a4dd`) [F]. Unary minus on longs had two latent defects fixed
in June (#123 missing `cld`, #124 hard-coded AD pair) [F].

**Structures.** Pass-by-value arguments (Fix 28) and return via a hidden
first argument (Fix 40) were implemented in February. The `STASG` family then
produced a long series of frame corruptions and crashes: through a register
pointer (#037), chain assignment (#100), `*to = *from` (#101), through pointers
in general (#102/#103, `strip_stasg_umul()`), large struct scratch overflow
(#107B), and finally char-aligned structs at odd offsets (#126, #127) [F]. The
#127 lowering was first a per-byte unrolled copy and was replaced the same day
by a fixed ~48-instruction loop because the unrolled form pushed the kernel's
BASE overlay over its window budget (`f10b6e5`; `git:pcc-bug-127-compact-loop-message.md:10-22`) [F].
A helper-call lowering was rejected because `buildtree(CALL)` from `clocal()`
corrupts pass-1 call state when a function contains two such copies
(`docs/old/nd100-assembler-fixes.md:2756-2761`) [F].

**Floating point.** Hardware FPP support was implemented in one commit on
2026-03-15 (`fe962f1`): a new `NDFLOAT` softfloat format, three-word constants,
load/store, arithmetic, negation, comparison via subtraction and sign test,
`fcret` [F]. Because only one CLASSC triple exists, mixed-type arithmetic
extracts the converted operand to memory (`8d81373`) [F]. The remaining defect
surfaced in July: `(long)double` used a single `dnz -020`, giving a 16-bit
result and a floating exception above 32767 (awk); the replacement `dtofix()`
decomposes the value into three non-overflowing pieces. The first version put
its two scaling constants inline behind literal fences and hung libc's `%f`
formatter (sort, ptx); the constants now go to a per-file `.data` block
(`e0fb42f`; `docs/old/worklog-2026-07-20.md`) [F]. Example from
`tests/nd100/350_fp_sub.expected`:

```
L261:
	.word 040004
	.word 0100000
	.word 00
	...
	ldf i [.word _a]		# fp load name
	jmp L266
L266:
	fsb i [.word _b]		# fp sub name
	jmp L268
L268:
	stf i [.word _c]		# fp store name
```

## 13. Assembler, linker, runtime, and library integration

The assembler is ragge's `nd100-as` in a fork maintained alongside this
project; seven of its bugs are logged here (Fixes 1-6, 39) and one more in the
March work log (`.byte` flush) [F]. The compiler's output depends on the
assembler's literal-pool behaviour: every jump is `jmp i [.word L]`, and
`Zq` fences flush pending literals after conditional branches, in the prologue,
after large constants, and in far-access preambles (`05310aa`, `724cf78`) [F].
cc2 removes fences that are not needed (`optfence`, 264 removed across the
February suite), forwards store-load pairs (`optload`) and deletes dead stores
(`optdead`) (`docs/old/nd100-assembler-fixes.md:1084-1137`) [F]. cc2 rejects any
dot directive other than `.globl`/`.word` inside a function, which is why the
`dtofix` constants had to move to end of file (`docs/old/worklog-2026-07-20.md:104-107`) [F].

The runtime in `lib/nd100/` (17 files) is not built by the top-level make;
its Makefile lists ten files and hard-codes the assembler by home path [F]. The
external `nd100-libc` carries its own copies of the CRT objects, and the
run-level tests link against it (82 `.linklibs` files) [F]. Run-level tests
began linking with `nd100-ld` on 2026-02-15 (`3013955`) [F].

Split I/D support (Change #064, 2026-03-26) and the far-access fences
(2026-05-17) are the two places where the kernel's memory configuration reached
into code generation [F].

## 14. Testing and validation

The suite grew from 112 tests (02-14) to 842 (07-20) [F]. Its rules
(`docs/old/test-creation-guide.md`; the old project notes): each test is a C file plus an
`.expected` assembly file; `.rc` gives the expected exit code; `.preprocess`
routes through cpp; `.linklibs` adds libc; `.compile_fail` marks a negative
test; `.xfail` marks a known limitation [F]. The three levels are compile
(diff), assemble, and run on `nd100x` [F].

XFAIL was used as a ratchet: markers were added for known gaps and removed when
fixed; the count reached 0 on 02-17, 03-09, 03-16 and permanently from 04-08
(`git log --diff-filter=AD -- 'tests/nd100/*.xfail'`) [F]. The only recorded
exception to the zero-XFAIL goal is the char-aligned struct copy regression,
whose failing shapes were kept out of the suite
(`docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md:101-107`) [F].

Reduced reproducers from BSD programs (tests 370-389) and from kernel patterns
(uiomove, tty, namei, cblock) anchor the suite to real code [F]. Every `.expected`
file was regenerated after each frame-layout change (475, 708, 734 and ~74
files at various dates), each time with a run-level check before regeneration
according to the commit messages (`c1fcf5b`, `docs/old/worklog-2026-07-20.md:60-63`) [F].

## 15. Rabbit holes and abandoned approaches

Each item cites the documents where the theory was stated and the evidence
that disproved or abandoned it.

1. **16-bit encoded byte pointers.** Recommended as the end state in
   `docs/old/nd100-byte-pointer-strategy.md:416` and
   `docs/old/nd100-challenges-explained.md:1531-1539`; never implemented [F].
2. **The L register as a fifth general register.** Analysed in
   `docs/old/nd100-challenges-explained.md:850-1038` and rejected in
   `docs/old/nd100-stack-frames.md:891-908` in favour of higher-impact work [F].
3. **The `optldd` peephole (Fix #42).** Written and superseded the same day by
   a `NEVER(RegD)` template constraint (Fix #43); removed in `f93d180` [F].
4. **Fix #41 as a code-generation bug.** `docs/nd100-loop-bug-analysis.md:8-13`
   asserted that indirect loads of globals fail at runtime; the closing report
   says the addressing "was correct all along" and the change was a build
   configuration (`docs/nd100-fix-41-final.md:11,63-69`). The two reports also
   disagree on which loop test failed [U].
5. **The long `!=` "frontend U* transformation".** `git:LONG_INVESTIGATION_REPORT.md:5,39-58`
   and `git:INVESTIGATION_FIX47.md` located the fault in pass-1 semantics and
   proposed explicit SOREG load templates (`git:LONG_SUPPORT_PLAN.md:12-13`); the
   shipped fix removed UMUL-stripping blocks in `trees.c` and used SBREG
   register constraints (`docs/old/nd100-assembler-fixes.md:1644-1701`). The
   interim `oconvert()` workaround (`3a4f0ae`, `16e2e1c`) was removed by Fix #48 [F].
6. **`sizeof(char[N])` returning N words.** Committed and reverted within the
   day (`1f9a89b`, `0845aed`, 2026-03-16); replaced by byte-packed char arrays [F].
7. **One word per struct char member (#112, May).** Committed and reverted the
   same day (`2873593`, `12e4452`); eleven days later the opposite decision
   (`ALCHAR 8`) was taken [F].
8. **Static `_ovf` overflow spill.** Shipped 2026-03-12, removed 2026-05-16
   because it was not re-entrant; its restriction on self-recursion went with it [F].
9. **`MIN_NNN=62`.** Introduced 2026-03-12 for helper scratch, made unnecessary
   by Fix #106 and removed 2026-05-31 [F].
10. **The kernel team's rdcr/rinc theory for Bug #114.** Shown algebraically
    equivalent to `cptr_sub` (`docs/old/worklog-2026-05-31.md:58-68`); the real
    cause was loop hoisting [F].
11. **Scratch-slot aliasing as the cause of #131.** The reporter's hypothesis
    (`docs/pcc-bug-131-...md:93-98`) was disproved by bisecting on the emulator;
    the cause was inline constants behind fences (`docs/old/worklog-2026-07-20.md:75-94`) [F].
12. **Extending the #127 byte loop to local destinations.** Tried and reverted
    because the loop counter's temporary was allocated over the destination
    slot (`docs/HANDOFF-charstruct-copy.md:65-74`) [F].
13. **Many reports that were not compiler bugs.** UEQ misread as "equal" three
    times (#032, #067), stale installed binaries (#066, wbuf/AUTOINIT), `SYS.h`
    macro (#115 indirect call), K&R prototypes (#089/#047), split I/D page
    faults in hand-written libc assembly (`docs/old/worklog-2026-03.md`,
    `docs/ai-chat.md:639-690`, `git:pcc-bug-115-indirect-call-not-pcc-message.md`) [F].

## 16. Major technical struggles and their resolutions

| Struggle | Duration | Resolution | Evidence |
|----------|----------|------------|----------|
| COLORMAP failures on char pointer expressions | 2026-03-10 to 03-16 (peak 15 commits on 03-15) | `classb_reduce()` levels 1-6, MOD/DIV extraction, MUL detection; "all 11 BSD programs compile" | `e173d43`, `1ac2931`, `997f783`, `8d81373` |
| Frames over 127 words | 02-15 (rejected) to 05-16 (re-entrant) | indirect B-relative far access | `06043b5`, `0d538ab`, `docs/old/nd100-large-frames.md` |
| Helper scratch overlapping locals | 03-12 (MIN_NNN) to 05-03 | dynamic scratch below the frame from NNN at B-1 | `04f868d` |
| Multi-word `STD`/`LDD`/`STF` semantics | 03-10 | helpers rewritten; cc2 invalidates both offsets | Fix 58; `docs/old/nd100-assembler-fixes.md:2001-2043` |
| Loop hoisting by pass-1 extraction | 03-29 (#034), 05-31 (#114), 06-08/11 (#118/#119), 06-12 (#120), 06-26 (#127 uses the flag) | `in_loop_cond` and inline COMOP/`spill_to_temp()` | `0925bad`, `e69fec8`, `942af31`, `bf9b27e` |
| Kernel memory layout interacting with codegen | 03-26 (split I/D), 05-17 (fences), 05-23 (`_ovno` clobber) | prologue via T; fences in preambles; `AUTOINIT 96` | `f0e9964`, `724cf78`, `d18f733` |
| Char packing and struct layout | 02-14 (ALCHAR 16), 03-16 (packing bugs), 05-25 (ALCHAR 8), 06-25/26 (#126/#127) | PDP-11 layout, byte-offset `offcon()`, byte loop | `5849ad3`, `e30bc1e`, `f10b6e5` |
| 32-bit float conversion | 07-20 | `dtofix()` and end-of-file constants | `e0fb42f` |

## 17. Breakthroughs and successful milestones

| Date | Milestone | Evidence |
|------|-----------|----------|
| 2026-02-17 | 122/122 tests at compile, assemble and run; struct return implemented | `d5b5f0c`, `5f161d5` |
| 2026-03-09 | all long XFAILs cleared, 168/168 | `2d88fc6` |
| 2026-03-15 | hardware floating point in one commit, 355 tests | `fe962f1` |
| 2026-03-16 | all 11 preprocessed BSD userland programs compile, 393/393 | `8d81373` |
| 2026-03-19 | source-parsed backend reference and PDF | `e28018a`, `717a036` |
| 2026-03-26 | split I/D binaries run (Change #064) | `f0e9964` |
| 2026-04-08 | 605/605, zero XFAIL, cast hard error, project story written | worklog, `9bc760f` |
| 2026-05-16 | re-entrant large frames, 708/708 | `0d538ab` |
| 2026-05-25 | PDP-11-compatible struct layout | `5849ad3` |
| 2026-06-12 (external) | 2.11BSD kernel boots to a shell prompt; 119 userland programs compile; 8 run via fork/exec | `bsd211_481:docs/PORT-STATUS.md` |
| 2026-07-20 | 842/842; awk, sort, ptx fixed on the port | `e0fb42f`, `docs/old/worklog-2026-07-20.md` |

## 18. Current compiler capabilities

See `docs/pcc-nd100-technical-status.md` sections 2-8 for the itemised
table. In summary [F]: full K&R and ANSI C subset used by 2.11BSD (functions,
prototypes, structs, unions, enums, bit fields, function pointers, switch,
inline asm), 16-bit `int`, 32-bit `long` with helper-based multiply/divide,
48-bit floating point with hardware instructions, two-word `char *` with
byte-correct arithmetic and comparison, struct pass/return by value, frames of
any size, split I/D safety, stabs enabled in the configuration, and a peephole
optimiser. The compiler also builds on macOS. Its diagnostic for `char *`
casts is an error by default.

## 19. Known defects and limitations

See `docs/pcc-nd100-technical-status.md` section 10 for the eleven recorded
items. The one recorded open regression (char-aligned struct copy from a
non-zero byte offset, 2026-06-26) has no later evidence of a fix [M]. `long
long` has no templates [I]. `unsigned long %` calls a `ulmod` that is not in
this repository [U]. The signed-char dereference template emits an invalid
instruction but is unreachable under `-xuchar` [F]. Byte stores into local
arrays generate long `rdcr`/`rinc` runs [F]. Nothing was ever run on physical
hardware [F].

## 20. Lessons learned (as stated in the record, with sources)

1. Instruction semantics must be read from the CPU manual or emulator source,
   not inferred from mnemonics: `STD` moves two registers (Fix 58), `SAA`
   sign-extends (#121), `DNZ` is 16-bit (#130), `UEQ` means unequal (#032,
   #067) (`docs/old/nd100-assembler-fixes.md:2001-2043`; `docs/old/pcc-bug-121-char-truncate.md`;
   `docs/old/worklog-2026-07-20.md`; `docs/old/worklog-2026-03.md`) [F].
2. Every pass-1 extraction is a potential loop-hoisting bug; the position of
   the emission relative to the loop label matters (#034, #114, #118-#120)
   (`docs/old/pcc-bug-120-loop-index-hoist.md:24-38`) [F].
3. A template constraint (`NEVER`, `NLEFT`, `NRES`) is often the whole fix;
   missing ones surface only under register pressure (#43, #56, #88, #109,
   #115B) [F].
4. Regenerating `.expected` files without a run-level check hides
   miscompiles; the record shows both the discipline and one case where
   `.expected` files had been generated by a buggy build (#107A,
   `docs/old/worklog-2026-05.md:98-100`) [F].
5. Bisection on the emulator beat hypothesis for #131 and #114; the project
   story's process notes say the same (`docs/old/nd100-pcc-project-story.md:465-481`) [F].
6. Bug numbering across teams needs one authority; the record has three
   systems and at least ten collisions (`docs/pcc-nd100-evidence-index.md` section 6) [F].
7. Documents that state their date and test count remain useful; the undated
   ones (five of the March documents, the FP plan) are the hardest to place [I].

## 21. Recommended next steps

Derived from the open items above; each is a suggestion, not a commitment.

1. Determine the status of the char-aligned struct copy regression by running
   the reproducer in `docs/old/pcc-bug-charstruct-copy-byte-offset-src-regression.md:28-48`
   against the current build; if still failing, decide between the two
   directions in `docs/HANDOFF-charstruct-copy.md:76-82`.
2. Provide or document `ulmod`; verify `unsigned long /` with bit 31 set.
3. Fix or remove the signed-char dereference template.
4. Reduce the `rdcr`/`rinc` expansion for constant-index byte stores.
5. Update the docgen prose for the spill chapter (`tools/pcc-docgen.c:2702-2789`)
   and regenerate.
6. Correct the stale figures and the assembler binary name in `README.md`,
   the old project notes, `docs/old/test-creation-guide.md`, `docs/old/nd100-large-frames.md`.
7. Carry out the documentation reorganisation in `docs/documentation-cleanup-plan.md`.
8. Consider the self-hosting and upstreaming paths already sketched in
   `docs/old/nd100-pcc-project-story.md:779-875`.

## 22. References and evidence index

All references are collected in `docs/pcc-nd100-evidence-index.md`: git
history (section 1), skeleton provenance (2), source files (3), tests (4),
documents (5), numbering systems (6), external repositories (7), and questions
that found no evidence (8).

## 23. Appendices

### A. Backend size, skeleton versus today

| File | Skeleton lines | Today | Notes |
|------|----------------|-------|-------|
| `arch/nd100/table.c` | 680 (94 entries) | 2,126 (215 entries) | 207 `@doc` annotations |
| `arch/nd100/local.c` | 470 | 2,823 | `classb_reduce`, char-struct lowering |
| `arch/nd100/local2.c` | 886 (19 zzzcodes) | 3,168 (48 zzzcodes) | `emit_b_op`, `dtofix`, `chpcomp` |
| `arch/nd100/code.c` | 331 | 413 | struct return, `ejobcode` |
| `arch/nd100/order.c` | 161 | 266 | `setorder`, `setbin`, `notoff` |
| `arch/nd100/macdefs.h` | 182 | 194 | `AUTOINIT 96`, `ALCHAR 8` |
| `cc2/cc2.nd100.c` | 533 | 1,022 | `optfence`, `optinsfence`, `optload`, `optdead` |
| `lib/nd100/*.s` | none | 17 files | |
| `tests/nd100/*.c` | none | 842 | |

### B. Fix and bug number crosswalk (selected)

| Number as written | Where | Subject |
|-------------------|-------|---------|
| Fix 1-6, 39 | fix log | assembler |
| Fix 7-61 | fix log | compiler and runtime, Feb-Mar |
| Fix #67, #68, #75-#83 | commit messages only | `classb_reduce`, `.word` char init, variable frames, static spill, OREG base, spill timing, STASG |
| Fix #77-#80, #88-#90, #106 | fix log | as titled |
| Bug #013-#047 | port teams (userland/kernel), `docs/ai-chat.md`, commits from 03-15 | BSD userland/kernel reports |
| Bug #091-#131 | work logs, `docs/pcc-bug-*.md`, commits from 05-24 | port reports; kernel and userland sequences overlap (#099, #100/#103, #102, #103, #115, #047, #031, #032) |
| Change #064 | kernel team | split I/D prologue |
| #112, #113, #114 | three meanings each | see `docs/pcc-nd100-evidence-index.md` section 6 |

### C. Documents whose conclusions were later contradicted

`docs/nd100-loop-bug-analysis.md` (indirect loads fail), `git:LONG_INVESTIGATION_REPORT.md`
and `git:LONG_SUPPORT_PLAN.md` (frontend cause, SOREG templates), `git:complete-xfail-fix-guide.md`
(ZR not implemented; test 144 in `pftn.c`), `docs/old/nd100-byte-pointer-strategy.md`
and `docs/old/nd100-challenges-explained.md` (16-bit pointers, L register),
`docs/fix-42-ldd-bug.md` (peephole approach), `docs/old/nd100-floating-point-plan.md`
body (no FP templates), `docs/pcc-bug-131-...md` (aliasing hypothesis),
`docs/ai-chat.md:1039,1078` (Bug 030 "not a PCC bug", later fixed as #91).
