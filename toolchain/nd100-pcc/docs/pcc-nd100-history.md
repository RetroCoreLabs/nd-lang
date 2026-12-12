# Teaching C to Speak Nord

> Citation note (2026-09-18): a reference written `git:<file>` names one of the 23
> working documents deleted from `docs/old/` in commit `817b7a2`; read it with
> `git show 4b03421:docs/old/<file>` (line numbers refer to that version).


## The PCC port to the ND-100, and the compiler that carried 2.11BSD onto Norsk Data hardware

Draft of 2026-09-18, written from the repository and its history.

How to read the citations: `hash` means `git show hash` in this repository;
`bsd:hash` means the same in the 2.11BSD port repository that lives beside
it; `old/<file>:<line>` is a document under `docs/old/`; `file:line` is the
source tree at commit `2e825c3`. Where the record does not say why something
was done, the text says so. Everything the record cannot support is in the
Open Questions at the end, phrased as a question.

---

## Contents

1. The absurd idea
2. What was inherited
3. The machine, as a compiler sees it
4. Bytes in a world of words
5. Four registers, and the lie the compiler tells itself
6. A stack frame with no stack pointer
7. The literal pool, or why every jump is indirect
8. Bring-up: the first eight days
9. The long-integer weekend
10. COLORMAP, and the week the BSD programs started compiling
11. Two years of frames in three months
12. Five bugs, told in full
13. What 2.11BSD demanded, and what it had to change about itself
14. Where it stands
15. Evidence appendix
16. Open questions for the maintainer

---

## 1. The absurd idea

This is the story of a C compiler being taught the instruction set of a
computer that does not have a byte address.

The computer is the ND-100, a 16-bit minicomputer series introduced by Norsk
Data of Oslo in 1979, microcoded, and backward compatible with the earlier
Nord-10 line. It shipped with the Sintran III operating system, whose core and
file system were written in Norsk Data's own Nord Programming Language; the
company's later system language was PLANC. Norsk Data was founded in 1967 and
dissolved in 1992. [Wikipedia: ND-100, Norsk Data, Nord Programming Language,
PLANC; URLs in section 15.] The ND-100 addresses memory in 16-bit words. It
has byte instructions, and this book will come back to them, but no addressing
mode names a byte. A pointer, to the hardware, is a word number. Everything in
the machine is written in octal; the generated code in this repository is
octal from the first line to the last (`tests/nd100/00_return_zero.expected`:
`.word 017`).

The software is 2.11BSD, the last BSD for the PDP-11, released in 1991 or
1992 depending on which announcement you count, and still receiving patches
into the 1990s. It needs the PDP-11's separate instruction and data spaces and
runs its kernel in overlays. [gunkies.org/wiki/2.11BSD;
wfjm.github.io/home/211bsd.] The port that this compiler serves started from
"original sources for bsd 2.11 v481" on 2026-03-08 (`bsd:20d25e6a`).

The compiler is PCC, the Portable C Compiler, written by Stephen C. Johnson at
Bell Labs in the mid-1970s, first shipped in Seventh Edition Unix, and shipped
with BSD until 4.4BSD replaced it with GCC in 1994. At the beginning of the
1980s the majority of C compilers were based on it. Anders Magnusson and Peter
A Jonsson restarted its development in 2007. [Wikipedia: Portable C Compiler.]
The version here is Magnusson's 1.2.0.DEVEL, a CVS snapshot dated 2023-10-17
(`configure.ac:5`, `DATESTAMP`, `CVS/Root`).

C insists that a `char *` can point at any individual character, that it can
be incremented, compared, and cast to `void *` and back, and that
`sizeof(char)` is 1. The ND-100 insists that an address is a word. Reconciling
those two positions is not a detail. It is most of this book.

This repository does not say why PCC was chosen. The port's planning
repository does. It was created on 2025-10-10 with seven commits in one day;
the compiler decision changed three times that day and ended with
"PCC-500 does NOT support ND-100 ... Implementation is BLOCKED" until a PCC
ND-100 back end existed, with an estimate of six to twelve months
(`$BSD211_DIR/docs/bsd-nd100-port-history.md` section 2, citing planning
commits 0369ed1, 969ddd3, dde7e61, 5056585). One of those commits, 969ddd3,
says "Anders is developing ND-100 backend": on 2025-10-10 the skeleton was
already being written, and its author is the only person the whole record
names on the compiler side (reported by the port session, 2026-09-18). The
planning log's first entry
gives four reasons for PCC: it was the standard compiler for 2.11BSD on the
PDP-11; it has a documented split between machine-independent and
machine-dependent code; its intermediate representation is simple enough for
a 16-bit target; and "historical authenticity"
(`$BSD211_DIR/docs/history/planning-repo/porting-log/001-toolchain-foundation.md`,
"The Portable C Compiler (PCC) was chosen because"). The same entry dates the
toolchain work, compiler fork, assembler, linker, libc and emulator, to
"2024 - February 2026"; that is a claim in a log, not something this tree
can verify. What this tree does show is that Magnusson had written a skeleton
ND-100 backend between 2021 and 2023, and that it arrived as a tarball on
2026-02-12. That is where this record starts.

## 2. What was inherited

The first commit, `1a066c6` on 2026-02-12, is titled "original version from
ragge" and contains 520 files: the upstream PCC tree, twenty other `arch/`
backends, and two things that were not part of the CVS checkout. One is
`arch/nd100/`, absent from `arch/CVS/Entries` and without a `CVS/`
subdirectory of its own. The other is `arch/nd100.tgz`, a tarball owned by
`ragge/staff`, timestamped 2026-02-12 11:26 to 11:29, whose six files are
byte-identical to the committed `arch/nd100/` (`tar tvzf arch/nd100.tgz`,
compared with `diff`).

Those six files carry CVS `$Id$` lines from Magnusson's own tree:

| File | Revision | Date |
|------|----------|------|
| `order.c` | 1.9 | 2021-11-21 |
| `table.c` | 1.10 | 2022-01-11 |
| `local2.c` | 1.22 | 2022-12-04 |
| `code.c` | 1.16 | 2023-08-12 |
| `local.c` | 1.23 | 2023-08-12 |
| `macdefs.h` | 1.20 | 2023-08-20 |

(`git show 1a066c6:arch/nd100/<file>`, line 1 of each.) The skeleton was
two years in the making somewhere else. The record here does not contain
those two years.

What the skeleton already knew is worth listing, because the port's shape was
set by it:

- `SZPOINT` was already 32 bits for `char *` and 16 for everything else
  (`macdefs.h:48` at `1a066c6`). The two-word character pointer was
  Magnusson's decision, not the port's.
- `SZFLOAT` and `SZDOUBLE` were both 48: the hardware format.
- `WORD_ADDRESSED` was defined; `ALCHAR` was 8; `AUTOINIT` was 0.
- The prologue already used a `csav`/`cret` convention with the frame size
  in an inline `.word` after the call (`local2.c` lines 48-62 at `1a066c6`).
- `twolcomp()` for 32-bit comparisons and a custom `COLORMAP()` existed.
- `table.c` had 94 templates in 680 lines. Twelve of them were marked
  `!!!!`, Magnusson's notation for "not finished". Five of those called
  helper routines named `ulrem`, `ulrem2`, `uldiv`, `uldiv2` that existed
  nowhere. One was a byte load: `"!!!! ldt AL\n ldx UL # umul d\n"`
  (skeleton `table.c:346-502`).
- `cc2/cc2.nd100.c`, the peephole optimiser, was a 533-line copy of the Nova
  one: its first line is `$Id: cc2.nova.c,v 1.2 2021/12/18`.
- The only prose was a six-line `arch/nd100/README`: "Class B. Two pairs;
  AD and TX. A and T are MSW, D and X are LSW. In memory: MSW is stored on
  lowest address, LSW on highest."

There were no tests, no runtime library and no documentation. The tools
around the compiler, an assembler (`nd100-as`, Magnusson's, in a fork), a
linker (`nd100-ld`), an emulator (`nd100x`) and a small libc, live in sibling
repositories and are named in `README.md` and `tests/nd100/run_tests.sh`.
Nothing in this tree says which of them existed on 2026-02-12 in what state,
except that six assembler bugs were found on the first day of use (section 8).

Seven months later the same six files are 9,000 lines, `table.c` has 215
templates, `local2.c` has 48 zzzcode letters, the peephole optimiser has
grown to 1,022 lines, and `!!!!` appears nowhere (`wc -l`; `grep`).

## 3. The machine, as a compiler sees it

A compiler does not care that a machine is elegant. It cares about nine
things, and on the ND-100 all nine are awkward. Each is stated once here and
resolved in the chapters that follow.

1. **Arithmetic happens in A.** Add, subtract, multiply, divide and shift
   operate on the A register, with D as the low half of a pair. Indexing goes
   through B or X. Byte access uses the T:X pair. Floating point uses the
   T:A:D triple. PCC assumes registers in a class are interchangeable
   (`old/nd100-codegen-strategy.md:112-215`; `macdefs.h:145-166`).
2. **Memory is words.** `LBYT` and `SBYT` compute
   `word = T + X/2, byte = X & 1`. A byte address needs two registers
   (`old/worklog-2026-05-23.md:89-91`, verified there against the emulator
   source).
3. **Displacements are eight bits.** `,b N` and `,x N` reach -128..+127 words
   from the base register (`old/nd100-large-frames.md:3-9`).
4. **There is no stack pointer.** Calls are `JPL` (link in L) and `EXIT`.
   Frames are software (`lib/nd100/csav.s` header).
5. **The assembler owns the literal pool.** A constant written `[.word N]` is
   collected by the assembler and dumped after a `jmp` not preceded by a skip;
   it must land within 128 words of its use (`old/nd100-codegen-strategy.md:1030-1107`).
6. **Some instructions move two or three registers.** `STD` and `LDD` move A
   and D; `STF` and `LDF` move T, A and D. There is no instruction that stores
   D alone (`old/nd100-assembler-fixes.md:2001-2043`).
7. **Instruction and data spaces can be split.** Under the 0411 memory
   configuration with PTM=1, a P-relative load reads instruction space while
   X-relative and absolute loads read data space (`f0e9964`, `724cf78`).
8. **Immediates are eight bits and signed.** `SAA 0377` loads 0xFFFF
   (`old/pcc-bug-121-char-truncate.md:19-35`).
9. **Float-to-integer conversion is sixteen bits.** `DNZ` produces one word
   and raises an error indicator on overflow (`old/worklog-2026-07-20.md:14-27`).

The ND-100 also has hardware stack frames (`ENTR`/`LEAVE`) with 128 words of
bookkeeping per frame and locals at positive offsets. The port does not use
them; the comparison and the reasons are in
`old/nd100-stack-frames.md:42-128`.

## 4. Bytes in a world of words

### 4.1 The representation

A `char *` on this compiler is two words: a word address and a byte index.
In registers it lives in the T:X pair (or A:D); in memory the word address is
stored first. That is `SZPOINT(t)` in `macdefs.h:48` and the six-line README.
Every other pointer is one word. So `sizeof(char *)` is 4 and
`sizeof(int *)` is 2, and the two cannot be cast into each other without
losing the byte index.

The alternative was analysed at length in February and never built. Two of
the design documents from 2026-02-16 recommend a 16-bit encoded byte pointer
as the end state (`old/nd100-byte-pointer-strategy.md:416`;
`old/nd100-challenges-explained.md:1531-1539`). No later commit or document
mentions the idea again. The record does not say why.

What the two-word pointer costs is visible in any test. Here is
`tests/nd100/85_char_ptr_arg.c` and the loop body of its generated code:

```c
int
sum_bytes(char *p, int n)
{
	int i, s;

	s = 0;
	for (i = 0; i != n; i++)
		s += p[i];
	return s;
}
```

```
L252:
	ldt ,b 2                # p, word address
	ldx ,b 3                # p, byte index
	lda ,b -7               # i
	jpl i [.word cptr_add ] # T:X += A, carrying between word and byte
	lbyt                    # A = byte at T:X
	copy sa dt
	lda ,b -8               # s
	radd st da
	sta ,b -8
```

A call, a byte load, and an add: that is `s += p[i]`. The argument `p` itself
took two words on the way in (`stt ,b -18; stx ,b -17` in the caller).

### 4.2 Pointer arithmetic, twice

The skeleton's arithmetic template for `p + 1` was `min UL`, an increment of
the byte index with no carry into the word address
(`old/nd100-compiler-challenges.md:182-191`). The port replaced it with two
assembly helpers, `cptr_add` and `cptr_sub`, in the first runtime library
(`4e172a0`). Their first version computed the byte address as `T*2`, which
overflows for any word address at or above 0x8000; Fix #35 on 2026-02-16
rewrote them with delta arithmetic that never forms `T*2` (`0bd634b`;
`old/nd100-assembler-fixes.md:1048-1059`).

The same overflow was then found again, in a different place. The comparison
zzzcode `Zv`, written the same day, converted both pointers to scalar byte
addresses to compare them:

```c
	case 'v': /* char ptr comparison via scalar byte addresses */
		...
			printf("\tsha zin 1\n");
			printf("\tradd sd da\n");
			printf("\tsta ,b -62\n");
			printf("\tcopy st da\n");
			printf("\tsha zin 1\n");
			printf("\tradd sx da\n");
```

(`git show 0bd634b:arch/nd100/local2.c`, `case 'v'`.) `sha zin 1` is the
`T*2`. It stayed until 2026-03-19, when the kernel team reported that
`p == NULL` evaluated true for a non-null pointer allocated by `malloc`
(`bsd:6d2259ee`, "char*==NULL comparison broken -- malloc succeeds but
ignored"). The compiler side first answered that the comparison code was
correct and the bug was a `malloc` return type (`old/ai-chat.md:1038-1101`),
then reversed itself: the address was above 32768, `sha zin 1` lost bit 15,
and the comparison was replaced by a word-by-word `twolcomp()` (Bug #091,
`e28018a`; `old/ai-chat.md:1433-1467`). In March 2026 the compiler and the
kernel disagreed about where the bug was for about a week. The correspondence
is kept in `old/ai-chat.md`.

The normalisation was finished on 2026-03-16: every `char *` plus and minus
goes through the helpers (`5cd69c4`), and on 2026-07-16 static initialisers of
the form `char *p = sym + N` were split into a word part and a byte part at
compile time (`fffd6c2`).

### 4.3 What `(int)p` means

For two months, casting a `char *` to `int` gave the word address. On
2026-04-08 Bug #098 changed it to the byte address `T*2 + X` (`675b73f`),
with 25 variant tests (`a4b383b`). The kernel had an idiom that depended on
the old meaning, `smd.c:129`: `buf_addr = (int)bp->b_un.b_addr;`. With the new
meaning the kernel stopped booting. The compiler side traced it, called it
Bug #099, and ruled it a kernel-side fix: read the word-address half of the
union directly (`old/worklog-2026-04.md:232-259`; the kernel commit is
`bsd:b5d63578`, "smd: read word-address half of b_un.b_addr directly (PCC
bug 098 followup)"). The same day the reverse cast, from `char *` to a word
pointer, became a hard error by default (`53b2974`). On 2026-06-12 the
`-Wno-error=charptr-cast` escape hatch was removed from every test in the
suite; six tests that had relied on it became `.compile_fail` tests
(`8ebfe34`). The port repository holds 94 patches to userland sources under
`patches/charptr/` (`$BSD211_DIR/usr/src/bin/nd100/patches/`), which is what
the cast error cost on the BSD side.

### 4.4 Chars in structs

`ALCHAR`, the alignment of a `char`, went 8 in the skeleton, 16 on the second
day of work, and 8 again on 2026-05-25 (`git log -G'define\s+ALCHAR'`). The
02-14 change gave every `char` a whole word (`bbf1b82`, "fix char local
variable byte addressing"); the record does not say whether that was a
deliberate layout decision or the quickest way past the char-local bug of that
day. With 16, every `char` member in a struct took a word, `.space` padding
came out in bytes where the assembler read words (Bug #032, `bc2d012`), and
the layouts did not match the PDP-11's. With 8 again, consecutive `char`
members pack two per word, `struct sgttyb { char a,b,c,d; int flags; }` is
three words instead of five, and every struct with a `char` in it changed
shape: an ABI break requiring a rebuild of libc, kernel and userland
(`5849ad3`; `old/worklog-2026-05-23.md:50-97`).

Packing brought its own bugs. A nested all-`char` struct can now start at an
odd byte offset; `offcon()` returned its word offset and floored the odd byte
away, so `t_rocol` and `t_erase` in the kernel's `struct tty` aliased each
other (Bug #126, `e30bc1e`). Copying such a struct then copied words at a
byte offset misread as a word offset (Bug #127, `6b9207b`), and the first
fix, a per-byte unrolled copy, pushed the kernel's BASE overlay over its
window budget; it was re-lowered the same day to a fixed loop of about 48
instructions (`f10b6e5`; `git:pcc-bug-127-compact-loop-message.md:10-22`). A
helper-call lowering was rejected because `buildtree(CALL)` from `clocal()`
corrupts pass-1 call state when a function contains two such copies
(`old/nd100-assembler-fixes.md:2756-2761`). The test sweep that followed
found a case that is still recorded as open: a char-aligned struct copied from
a source at a non-zero byte offset (a by-value parameter, a pointer member, a
function result). The analysis, a reverted fix attempt, and a verification
matrix are in `old/pcc-bug-charstruct-copy-byte-offset-src-regression.md`
and `pcc-nd100-open-items.md`. No commit after 2026-06-26 touches it.

## 5. Four registers, and the lie the compiler tells itself

PCC's register allocator colours a graph. It wants to be told how many
registers exist in each class and which ones overlap. The ND-100 gives it A,
D, T and X as class A; the pairs AD and TX as class B (for `long` and
`char *`); and the triple ADT as class C (for floating point). Every pair and
the triple overlap the singles (`macdefs.h:145-166`; generated
`pcc-nd100-backend/09-registers.md`).

The trouble is that these registers are not interchangeable. The port's
answer, stated in the February strategy document and unchanged since, is to
lie: present the four as if they were general purpose, let the templates emit
`copy` instructions whenever an operand is in the wrong register, and clean
up afterwards in the peephole optimiser (`old/nd100-codegen-strategy.md:69-108`;
generated `14-regstrategy.md`). The February cc2 removed 332 lines, 2.4 per
cent, from the suite of that day (`341e40e`).

Two mechanisms grew around the lie.

**Template constraints.** `NEEDS(...)` clauses pin operands: `NLEFT(RegA)`
for arithmetic, `NRES(RegTX)` for byte-pointer loads, `NEVER(RegD)` where a
`ldZA` would otherwise expand to `ldd` and load two registers. A striking
number of fixes were nothing but a missing constraint: #43 (`c51531b`), #56
(`a30e77d`), #88, #109 (`31e326e`), #115B (`7545850`). The first of these was
the end of a one-day detour: Fix #42 on 2026-03-07 added a peephole pass
`optldd` to turn `ldd ,x N` back into `lda` (`fe961e0`), and Fix #43 the same
day replaced it with `NEVER(RegD)` on the template, described in the commit
as "other LLM's suggested fix" (`c51531b`); `optldd` was deleted (`f93d180`).

**Pass-1 rewriting.** Only one TX pair and one AD pair exist. An expression
that needs two byte pointers at once, plus an accumulator to compute an index,
cannot be coloured, and PCC reports "cannot color graph - COLORMAP() bug?".
The port's answer is `classb_reduce()` in `arch/nd100/local.c`, added on
2026-03-12 (`1ac2931`): a pattern matcher in `clocal()` that detects the
shapes and moves a sub-expression into a temporary before the allocator sees
it. Its header comment explains the arithmetic of the problem:

```c
 * The Sethi-Ullman demand count (classb_demand) guides when
 * reduction is needed.  With only 2 CLASSB pairs that overlap
 * all 4 CLASSA registers, demand >= 2 means zero CLASSA
 * registers remain for intermediate work like indirect loads.
```

(`arch/nd100/local.c:1927-1930`.) It began with two levels and has six
(`local.c:1961-2300`). Section 10 tells what it took to get there.

The lie has a cost the record shows plainly: `local.c` is the most-committed
file in the backend (78 commits, against 73 for `table.c` and 70 for
`local2.c`), and four of the last twenty bugs were caused by the reducer
itself moving code out of a loop (section 12.4).

## 6. A stack frame with no stack pointer

The skeleton's prologue was three instructions and a word:

```
	copy sl da
	jpl i [.word csav ]
	.word NNN
```

with `NNN = p2maxautooff + maxargsz` computed per function (`local2.c:48-62`
at `1a066c6`). `csav` was to compute a new frame below the caller's and store
the old B and the return address. There was no `csav`; the runtime did not
exist.

The first `csav.s` (`4e172a0`, 2026-02-14) came with a change that the commit
explains: "Fixed frame size (NNN=62, 64 words total) for all functions to
resolve argument corruption caused by caller/callee frame size mismatch in
csav." The diff in `local2.c`:

```
-	printf("	.word 0%o\n", p2maxautooff + maxargsz);
+#define FIXED_NNN 62
+	if (p2maxautooff + maxargsz > FIXED_NNN)
+		werror("frame too large (%d words, max %d)",
+		    p2maxautooff + maxargsz, FIXED_NNN);
+	printf("	.word 0%o\n", FIXED_NNN);
```

Every function got 62 words whether it needed two or sixty, and a function
that needed more got a warning. That lasted four weeks. The convention then
changed five more times, each for a reason the commit states:

| Date | Change | Commit |
|------|--------|--------|
| 03-12 | Variable NNN again, stored in the frame at B-1 so `csav` can find the caller's size; `AUTOINIT` 16 | `1c53ebb` |
| 03-26 | NNN loaded into T with a P-relative `ldt` before the call, because under split I/D `csav`'s read of the inline word through L went to data space and "every function call crashed" (Change #064, requested by the kernel team) | `f0e9964` |
| 04-22 | `AUTOINIT` 32: B-2 reserved for the kernel overlay number `_ovno` | `d23deee` |
| 05-16 | `AUTOINIT` 80: B-3..B-5 reserved as far-access scratch; NNN no longer capped at 127 | `0d538ab` |
| 05-23 | `AUTOINIT` 96: `_ovno` moved from B-2 to B-6, because `STD ,B -3` writes its second word into B-2 and 173 places in the kernel did that, corrupting the overlay number ("bad dir I=0") | `d18f733` |
| 05-31 | The `MIN_NNN=62` floor removed; minimum frame 14 words | `e69fec8` |

The port's record supplies the request dates for the ones it asked for:
Change #064 on 2026-03-26 (its planning file `pcc-bugs/064-split-id-csav-nnn.md`);
the per-frame `_ovno` slot on 04-19 (`bsd:439924f1`, worklog of that day);
re-entrant frames over 127 words on 05-16 (`docs/toolchain-bugs/pcc-bug-frame-nnn-limit.md`);
the far-access fences on 05-17 (`docs/toolchain-bugs/pcc-bug-ovno-corruption.md`);
the move of `_ovno` to B-6 on 05-23 (`docs/toolchain-bugs/retracted/pcc-bug-std-b-minus-3-spill.md`,
which records "173 instances ... Took 1 full day of DAP watchpoints"). By
the port's commit record the "layout fragility / bad dir I=0" family of
2026-05-07 to 05-23 is the compiler-related problem that blocked the kernel
longest (port session, 2026-09-18; `bsd:ccd0e1fb`, `bsd:57bc64b0`,
`bsd:4fb5490c`).

The 05-23 change has a footnote in the work log: it was committed to this
repository by the kernel team without prior agreement, then validated and
kept (`old/worklog-2026-05-23.md:23-40`). Who "the kernel team" is, the record
does not say (open question 8).

The convention as it stands (`lib/nd100/csav.s`, `arch/nd100/local2.c:104-116,
270-284`):

```
_func:
	ldt [.word NNN ]        # frame size, read from instruction space
	copy sl da              # return address into A
	jpl i [.word csav ]     # L now points at the .word below
	.word NNN               # kept for compatibility, no longer read
	jmp Lbody               # literal fence
```

`csav` computes `callee_B = old_B - caller_NNN - 3`, which places the callee's
B+2 exactly on the first word the caller stored at its `stkcallpos`, so
arguments are never copied. Below B the six reserved words are NNN, a pad,
three far-access scratch slots and `_ovno`; the first local is at B-7.
`NNN = p2maxautooff + max(maxargsz, 8)`: the eight is the scratch area that
`__ldiv`, `__lmul`, `cptr_norm` and the float conversion use, which before
Fix #106 on 2026-05-03 lived at fixed offsets B-43..B-62 and overlapped the
locals of any large frame (`04f868d`).

Large frames are their own chapter in the frame story. The 8-bit displacement
means a local beyond B-128 cannot be named in one instruction. The first
answer, on 2026-03-12, was to reject such functions (test 275 marked XFAIL,
`1c53ebb`); the same day a second answer shipped: spill the far locals to a
static `.bss` area `_ovf` and address them absolutely, refusing direct
self-recursion because the area is shared (`06043b5`). That held until the
kernel needed `namei()` to be re-entrant across `sleep`/`wakeup`. On
2026-05-16 the static area was removed and far locals stayed on the stack,
reached through a pointer computed into B-3 (`0d538ab`). The emission routine
shows the price:

```c
		} else if (op[2] == 'a' || is_dbl) {
			/* lda/ldd/ldf: A being loaded, no save */
			printf("\tcopy sb da\n");
			emit_add_imm(boff);
			printf("\tsta ,b -3\n");
			printf("\t%s i ,b -3\n", op);
		} else {
			/* ldx/ldt: A might be live, save it */
			printf("\tsta ,b -4\n");
			printf("\tcopy sb da\n");
			emit_add_imm(boff);
			printf("\tsta ,b -3\n");
			printf("\tlda ,b -4\n");
			printf("\t%s i ,b -3\n", op);
		}
```

(`arch/nd100/local2.c:200-214`.) Six to eight instructions per access, plus
a literal fence after the `add [.word ...]`, which the next day's commit added
because under PTM=1 the absolute-mode read of the literal went to data space
and `namei()` read an inode size of 131072 instead of 1024 (`724cf78`;
`old/nd100-large-frames.md:149-175`). `mip/match.c`, a machine-independent
file, gained 32 lines so that the backend knows which mnemonic it is about to
emit (`git diff --stat 1a066c6 HEAD -- mip`).

## 7. The literal pool, or why every jump is indirect

The assembler, not the compiler, places constants. A `[.word N]` operand is
queued and written out after the next `jmp` that is not preceded by a skip
instruction, and the reference must be within 128 words. On 2026-02-15 a
function of 350 instructions would not assemble. The fix (`05310aa`) was to
make every jump indirect, `jmp i [.word L]`, so that no branch has a range
limit, and to insert "literal fences", a `jmp Lnext; Lnext:` pair that forces
the assembler to flush its queue: after every conditional branch, in the
prologue, and after large constant loads. That is why the smallest function in
the suite has a `jmp L250` immediately followed by `L250:`
(`tests/nd100/00_return_zero.expected`).

The peephole optimiser's first job, added the next day, is to remove the
fences that turn out not to be needed: `optfence()` removed 264 of them across
the February suite (`341e40e`; `old/nd100-assembler-fixes.md:1084-1137`). The
mechanism resurfaced twice as a bug: once when the far-access preamble needed a
fence of its own (section 6), and once when two fenced inline constants in one
function hung libc (section 12.5).

## 8. Bring-up: the first eight days

The compiler emitted assembly on day one, and the assembler could not read it.
Every PCC function calls `csav` through `[.word csav]`, which exercises the
assembler's delayed-literal mechanism, and six bugs in that mechanism blocked
all assembly-level testing: a double free in `delay_reload()`, a segmentation
fault in `relocate()`, a rejected operand form in `SKP`, a wrong range check
for `SAA`, and two missing mnemonics, `rexo` and `cm2`
(`old/nd100-assembler-fixes.md:10,18-259`; the fixes are in the assembler's
own repository). By the evening of 2026-02-13, 110 tests compiled and
assembled and ten ran on the emulator; struct arguments, struct return, long
comparisons, bit fields and floating point were listed as missing
(`old/nd100-compiler-challenges.md:1272-1461`).

The next six days, in commit order:

- 02-14: the fixed frame, the runtime library, templates for division,
  shifts and comparisons, a 112-test suite with two XFAILs (`4e172a0`).
- 02-15: the emulator learned a `HALT` instruction so `crt0` could stop it;
  the stack was moved out of the emulator's shadow memory at 0xFF00
  (`9202e40`, `2019269`); struct arguments (`4d5cdf4`); run-level tests
  started linking with the real linker (`3013955`); branch relaxation
  (`05310aa`); the multiply template and the first byte-pointer comparison
  (`1f3b57c`).
- 02-16: the helper overflow (Fix #35) and a test-runner bug in which dash's
  `echo` ate the `\0` in `char c = '\0'` (`0bd634b`); the peephole optimiser,
  the menu_test stress program, and six design documents (`341e40e`).
- 02-17: struct return through a hidden first argument (`d5b5f0c`): 122 of
  122 tests, the first zero-XFAIL state.
- 02-19: the discovery that no initialised global had ever contained its
  value. The skeleton's `ninval()` returned 1, "I emitted it", without
  emitting anything:

```c
 int
 ninval(CONSZ off, int fsz, P1ND *p)
 {
-	switch (p->n_type) {
+	TWORD t = p->n_type;
+	...
+	case LONG:
+	case ULONG:
+		lv = (long)glval(p);
+		printf("\t.word %ld\n", (lv >> 16) & 0xffff);
+		printf("\t.word %ld\n", lv & 0xffff);
+		return 1;
 	case FLOAT:
 	case DOUBLE:
 	case LDOUBLE:
-		cerror("ninval");
+		cerror("ninval: floating-point initializers not implemented");
+		return 1;
+	default:
+		return 0;
 	}
-	return 1;
```

(`6026c3f`.) The fix was modelled on the pdp11 backend's version, and the
report written for it, `arch/nd100/BUGS.md`, is the only prose the skeleton
ever got in its own directory (now `old/bug-ninval-...` is not a file; the
report is `docs/old/` no, it stayed at `arch/nd100/BUGS.md`).

Then nothing here for sixteen days. This repository does not say what
happened between 2026-02-19 and 03-07. The port's history says the boot-chain
repository (`nd-bsd`, stage-1 and stage-2 loaders) has commits from
2026-02-19, and that the port repository itself starts on 03-08 with the
first kernel boot to a banner on the emulator the same day
(`$BSD211_DIR/docs/bsd-nd100-port-history.md` section 2; `bsd:b42bbe44`).
So the compiler stood still while the loader that would need it was built.

## 9. The long-integer weekend

On 2026-03-07 twenty edge-case tests went in, five of them marked XFAIL for
32-bit `long` comparison and multiplication, together with five planning
documents in a single commit (`0365da8`). The next day has twenty commits.

The documents of that weekend are the messiest part of the record and are
kept for that reason. They disagree with each other about the template
approach (register constraints versus explicit loads), about how many
templates were added (18 or 10), and about whether `==` was affected
(`git:LONG_IMPLEMENTATION_STATUS.md:26-30,100`;
`git:LONG_INVESTIGATION_REPORT.md:57,71-72`; `git:LONG_SUPPORT_PLAN.md:12-13`).
Their shared diagnosis was that `a != b` on longs failed with "Cannot generate
code, node op U*" because pass 1 transformed the comparison into a dereference.
An interim workaround in `trees.c` made `!(a == b)` work (`3a4f0ae`,
`16e2e1c`). A plan for an unattended debugging session was written
(`git:AUTONOMOUS_FIX_PLAN.md`); nothing shows it was followed.

The fix that shipped on the evening of 03-08 says something different. Fix #47
(`561da87`) removed two blocks from `cc/ccom/trees.c` that had been added
during the investigation itself and that stripped `UMUL` nodes off long
operands, leaving "naked PTR-to-LONG addresses instead of proper OREG nodes
the backend needs for template matching":

```
-	/* Fix #50: Unwrap U* nodes from comparison operands for LONG types
-	   This handles cases where local LONG variables are wrapped in UMUL
-	   dereference nodes. Unwrap them before type processing and backend */
-	if ((p->n_op == LT || p->n_op == LE || p->n_op == GT || p->n_op == GE ||
-	     p->n_op == EQ || p->n_op == NE || ...
```

It added eight templates constrained to the AD and TX pairs, and rewrote
`twolcomp()` because "ND100 has AL=MSW and UL=LSW, inverted from PCC's
original U=upper/L=lower assumption": the most significant word is compared
first, the least significant word breaks ties, unsigned. The generated code
for `a >= b` on two longs is three skips and three indirect jumps:

```
	ldd ,b -8               # a into A:D
	ldt ,b -10              # b into T:X
	ldx ,b -9
	skp dt gre sa           # MSW decides false?
	jmp i [.word L255 ]
	skp da gre st           # MSW decides true?
	jmp i [.word L256 ]
	skp dd mlst sx          # LSW, unsigned
	jmp i [.word L255 ]
```

(`tests/nd100/151_long_ge.expected`.) Fix #48 the next morning added
`__lmul.s`, taught `rmove()` to copy register pairs, removed the interim
`trees.c` hack, and cleared all five XFAILs: 168 of 168 (`2d88fc6`). The
commit also records that the multiply instruction `RMPY` was wrong in two
emulators (`old/nd100-assembler-fixes.md:1758`); the second emulator is not
otherwise identified (open question 14).

Division and modulo went through four helper versions in three months:
two-step `RDIV` (Fix 54, 03-09); single-register rewrite after the discovery
that `STD` moves two registers (Fix 58, 03-10, section 12.1); a halving trick
because the second `RDIV` quotient could exceed 32767 (Fix 60, 03-10); and a
full 32-by-32 shift-subtract core after the port found wrong results for a
negative divisor (Fix #125, `500a4dd`, 2026-06-25), by which time the
2.11BSD tree had already restructured the helpers on its own
(`git:pcc-bug-124-long-uminus-divisor-message.md:61-68`).

## 10. COLORMAP, and the week the BSD programs started compiling

Between 2026-03-12 and 03-16 the port repository was throwing real programs
at the compiler, and the compiler was refusing to allocate registers for
them. "cannot color graph - COLORMAP() bug?" appears in the correspondence
for `dc`, `patch`, `passwd`, `find`, `tbl`, `awk`
(`old/ai-chat.md:63-98,197-238,300-340`). On 2026-03-15 alone there are
fifteen COLORMAP commits: `grep` (`compile()`'s `|=` pattern, `4fcd294`,
`2d9a717`), `od`, `df`, `fgrep`, `crypt`, the kernel's `tty.c` and `uiomove`,
`classb_reduce` levels 5 and 6 (`14312a3`, `997f783`), a `MAXLOOP` increase
reverted after "a bad sed edit" broke `local2.c` (`a75d303`), a commit whose
whole content is "clean up failed sort/spline fix attempts, restore stable
baseline" (`61ef80d`; what the attempts were, the record does not say), the
only merge commit in the history (`22d20a2`), and six reproducer tests marked
XFAIL for what was still failing (`0461acf`).

The next morning: "All 11 BSD preprocessed programs now compile: crypt, df,
fgrep, iostat, ls, od, savecore, shutdown, sort, spline, tar. Test suite:
393 PASS, 0 FAIL, 0 XFAIL" (`8d81373`). The commit lists three fixes. The
first extended `classb_reduce` to extract compound multiply-based indices
(`6*i+j`, `2*blksize`) while treating a type conversion as transparent "to
avoid hoisting simple loop counters out of loops". The second is the floating
point rule that only one accumulator triple exists, so a converted integer
operand must be spilled to memory before `fmu` can read it. The third
re-bases X with `aax` for struct copies over 127 words. The port's own log for
the same day reads "Phase U1 -- 101 OK, 106 on disk" and, that evening, 105
of 110 (`bsd:99f4cb68`, `bsd:ec30b029`).

Floating point itself had arrived the day before in a single commit
(`fe962f1`): a new `NDFLOAT` softfloat format for the 48-bit hardware
representation (15-bit exponent biased 16384, 32-bit mantissa), three-word
constants, load, store, the four operations, negation by flipping the sign
bit, comparison by subtraction and sign test, and `fcret`, an epilogue that
does not use T as scratch because T holds the exponent. Integer-to-float and
float-to-integer conversions were listed as "not yet implemented" in that
commit; the second of those would come back in July (section 12.5).

## 11. Two years of frames in three months

The word "frame" runs through the record like a fault line. Seven of the
bugs the kernel team reported in April and May are frame-layout bugs:

- #096: a store to a struct field at offset > 127 was silently dropped;
  the root cause was that `rmove`-for-`NLEFT` does not update the register
  recorded in the OREG node (`abcdf8f`; `old/worklog-2026-04.md:61-84`).
- #105: a 256-byte local array overlapped the outgoing argument slots at
  `,b -128` (`570eb89`), with two follow-ups the same day.
- #104: `u.u_error`, a `char` member of the kernel's user structure at a
  fixed address, was written through the byte-pointer path into a shadow
  address in BSS; the work log records that the kernel team had been
  debugging the symptom, `exec` returning a stale `ENOENT`, "after 4 months"
  (`011d1e6`; `old/worklog-2026-05.md:5-48`). The port's session points out
  that "4 months" is the report's own claim: the port's git shows the chase
  on 2026-05-06 only (`bsd:ba6207ba`, "identify exec ENOENT root cause --
  PCC u.u_error BSS shadow"), after a same-day workaround changing
  `char u_error` to `int` (`bsd:069f4b60`) was reverted (`bsd:2e852d16`)
  and the compiler fix applied (`bsd:558832d4`). Ten kernel compilation
  units each stored to a different wrong address.
- #107A: `emit_b_op()` checked the 8-bit range before the spill condition,
  so a far-zone offset that happened to fit in eight bits got a direct `,b N`
  and read a stale slot; the kernel team caught `namei()`'s locals holding
  0xFFFE and NULL with the emulator's debugger (`c9b1b40`;
  `old/worklog-2026-05.md:52-66`).
- #108: `std i [.word 00]` for a long member at an absolute address, because
  `adrput()` applied a `>> 16` meant for inline long constants to the address
  of a NAME (`b430e59`).
- The `_ovno` clobber of 05-23 (section 6).
- The `STD ,B -3` spill needing a pad word, the reason `AUTOINIT` is 96 and
  not 80 (`d18f733`).

None of these are compiler-theory bugs. They are the consequence of building
a stack out of eight-bit displacements on a machine that stores two words
when asked to store one.

## 12. Five bugs, told in full

### 12.1 `STD` is not "store D" (Fix 58, 2026-03-10)

Symptom: `17L % 5` returned 0 instead of 2, and `17L / 5` returned 0 instead
of 3, in tests 158 and 159 at run level (`old/nd100-assembler-fixes.md:2008-2010`).

The helpers `__ldiv.s` and `__lrem.s`, written the day before, saved their
inputs like this:

```
	sta ,b -50		# B-50 = dividend MSW
	std ,b -49		# B-49 = dividend LSW
```

The author read `std` as "store D". It is "store double": A goes to B-49 and
D to B-48. The next instruction, `sta ,b -48`, then overwrote D's copy with
the divisor, and B-49 held the most significant word twice. Later,
`ldd ,b -49`, read as "load D", loaded A as well. The fix replaced every
`std`/`ldd` in both files with single-register moves:

```
-	sta ,b -50		# B-50 = dividend MSW
-	std ,b -49		# B-49 = dividend LSW
+	# Save inputs (NOTE: std is double-word, stores A AND D)
+	sta ,b -50		# B-50 = dividend MSW (A)
+	copy sd da
+	sta ,b -49		# B-49 = dividend LSW (was in D)
```

(`18d2307`.) There is no instruction that stores D alone; the idiom is
`copy sd da; sta`. The same commit fixed Fix #57, in which a long constant
was loaded into the AD pair on top of the value it was to be compared with,
"so all long EQ/NE comparisons with constants were silently comparing the
constant with itself."

The lesson was written down at once and applied twice more: `stf`/`ldf` move
three registers, which shaped the floating point work five days later, and
the peephole optimiser's dead-store pass had to invalidate both words of a
`std` (the old project notes, "STD/LDD double-word"). Five weeks later `STD ,B -3`
writing into B-2 is the reason the frame has a pad word (section 6).

### 12.2 `(int)p` and the kernel that stopped booting (Bugs #098 and #099, 2026-04-08)

Symptom, compiler side: `(int)cp & ~CROUND` in the kernel's `tty_subr.c`
clist code computed with the word address of a `char *`, so alignment tests
on byte pointers were wrong (`old/worklog-2026-04.md:171-192`).

Fix: SCONV templates that compute `T*2 + X`, and `clocal()` extraction of the
converted operand to a temporary in comparisons and arithmetic so that the
conversion's use of register A does not collide (`675b73f`, with 25 variant
tests in `a4b383b`).

Symptom, kernel side, the same afternoon: the kernel no longer booted with
the new compiler. The port's analysis found `smd.c:129`,
`buf_addr = (int)bp->b_un.b_addr;`, which had relied on the cast returning
the word address; the disk driver now got a byte address and read the wrong
sectors. The compiler side called this Bug #099, noted "Cannot revert", and
recommended reading the word half of the union directly
(`old/worklog-2026-04.md:232-259`). The kernel did (`bsd:b5d63578`,
`bsd:07bc0917`).

This is the one place in the record where a semantic decision was taken
rather than a bug fixed, and it had a price on both sides: 94 source patches
in the port for the cast that became an error (`$BSD211_DIR/usr/src/bin/nd100/patches/charptr/`),
and on the compiler side a `.compile_fail` test category invented the same
day so that "this must not compile" could be tested (`d032a20`).

### 12.3 `saa 0377` is 0xFFFF (Bug #121, 2026-06-12)

Symptom: the Bourne shell's `readc()` marks a character with a sentinel bit,
`MARK = 0100000`, and strips it by assigning to a `register char`. The strip
did nothing. Assigning an `int` to an automatic or register `char` did not
truncate to eight bits at all, while assigning to a static or global `char`
did (`267fb62`).

Root cause: the truncation template masked with `AND 0377`, and loaded the
mask with the set-immediate instruction:

```
 { SCONV,	INAREG,
 	SAREG,	TWORD,
 	SAREG,	TCHAR|TUCHAR,
 		NEEDS(NREG(A,1), NEVER(RegD)),	RLEFT,
-		"	saZA 0377\n"
+		"	ldZA [.word 0377]\n"
 		"	rand sZA dZD\n", },
```

`SAA` sign-extends its eight-bit field. 0377 has bit 7 set, so the mask was
0xFFFF and the `AND` kept everything. Globals were unaffected only because
they are stored with `sbyt`, which truncates on its own. The fix loads the
mask from the literal pool, in three templates. The change disturbed register
allocation in every function that converts `int` to `char`, so about 74
`.expected` files were regenerated after each was re-run at run level
(`267fb62`; `old/pcc-bug-121-char-truncate.md`).

Making truncation real exposed a latent bug in the suite itself: a comparator
that returned a difference as `char` now wrapped negative results into
positive bytes (test 618, corrected to return `int`). And the analysis noted,
in passing, that the signed-`char` dereference template emits an invalid
instruction. It is unreachable under `-xuchar`, the flag every test uses; it
is still there (`pcc-nd100-open-items.md` item 2).

### 12.4 The comma operator, three fixes deep (Bugs #118, #119, #120, 2026-06-08 to 06-12)

This is the bug that best shows what `classb_reduce()` costs.

First symptom (#118): `(f = standin, f->fnxt != f->fend)` read `f->fnxt`
with the old value of `f`. The reducer, called from `clocal()` while pass 1
evaluated the right side of the comma, extracted the byte-pointer reads to a
temporary with `ecomp()`, which emits code immediately, and so the reads were
emitted before the assignment on the left. Fix: in the grammar's `eve()`,
emit the left side first:

```
-			p1 = eve(p1);
-			r = buildtree(p->n_op, p1, eve(p2));
+			ecomp(eve(p1));
+			r = eve(p2);
```

(`f22d799`.) Narrowed the same day to user-visible assignments (`54f92ea`).

Second symptom (#119), three days later: `while (c = getchar(), test(c))`
called `getchar` once. The eager `ecomp()` had dropped `c = getchar()` into
the loop's preheader, before the label that the back edge jumps to, so every
iteration reused the first character and the shell spun. Fix: gate the eager
emission on a flag, `in_loop_cond`, which pass 1 already set around `while`
conditions (it had been introduced for Bug #114 on 05-31, when
`(iop)->_ptr++` inside `while (--n > 0 && (c = getc(iop)) != EOF)` was hoisted
the same way), and set it for `for` loops too:

```
-forprefix:	  C_FOR  '('  .e  ';' .e  ';' {
+forprefix:	  C_FOR  '(' {
+			extern int in_loop_cond;
+			in_loop_cond = 1;
+		} .e  ';' .e  ';' {
+			extern int in_loop_cond;
+			in_loop_cond = 0;
```

(`942af31`.) Third symptom (#120), the next day: the shell's lexer,
`while (c = nextc(0), _ctype1[(c)&0377] & T_SPC)`, evaluated the masked index
once. The reducer had three separate places that extracted an index with
`ecomp()`, and all three had the same preheader problem. Fix: a new
`spill_to_temp()` that, inside a loop condition, keeps the extraction in the
tree as `COMOP(ASSIGN(TEMP, expr), TEMP)` instead of emitting it (`bf9b27e`;
`arch/nd100/local.c:1833`).

Four bugs, one mechanism: any pass-1 extraction is a hoist, and a hoist
before a loop label freezes a side effect. The kernel team's own theory for
#114, that the `rdcr`/`rinc` address arithmetic was wrong, was shown
algebraically equivalent to `cptr_sub` and discarded
(`old/worklog-2026-05-31.md:58-68`).

### 12.5 Sixteen-bit `DNZ`, and the fix that broke `sort` (Bugs #130 and #131, 2026-07-20)

Symptom: `echo 500 600 | awk '{print $1*$2}'` died with a floating exception.
awk keeps numbers as `double` and tests integer-ness with
`(long)fval == fval` (`old/pcc-bug-130-double-to-long-16bit-dnz.md:54-61`).

Root cause: the three double-to-integer templates emitted one `dnz -020` and
sign-extended the result:

```
-		"	dnz -020\n"
-		"	copy sa dd\n"
-		"	rclr da\n"
-		"	bskp zro 070 dd\n"
-		"	  radd cm1 cld ad1 sa da\n", },
+		"ZX", },
```

`DNZ` converts the accumulator to a single-precision fixed-point value in A
and sets the Z error indicator when the magnitude exceeds 32767; 2.11BSD maps
a user-mode Z error to `SIGFPE`. The high word of any result was only ever 0
or -1. The fix, `dtofix()` in `local2.c`, takes the value apart with three
scalings that cannot overflow:

```
	hi  = |d| / 65536	dnz -040	(0..32767)
	r   = |d| - hi * 65536
	mid = r / 256		dnz -030	(0..255)
	lo  = r - mid * 256	dnz -020	(0..255)
```

with the sign saved first and restored at the end (`e0fb42f`;
`old/worklog-2026-07-20.md:29-51`).

Second symptom, from the port, before the first fix was committed: `sort` and
`ptx` went from green to hanging with no output. An A/B by libc object
narrowed it to `stdio/doprnt.o`, whose `%f` formatter `_dp_fnum` holds two of
the new conversions. The reporter's hypothesis was scratch-slot aliasing
(`old/pcc-bug-131-double-to-long-regression-dp-fnum.md:93-98`). Bisecting on
the emulator with one conversion at a time disproved it: either conversion
alone was fine; both together hung. The first `dtofix()` had emitted its two
scaling constants (-65536.0 and -256.0) as `.word` data inline in the
instruction stream, jumped over by a literal fence, and two such fences in
one function were more than the assembler's pool mechanism could survive. The
constants moved to a single `.data` block at end of file, emitted by
`ejobcode()`:

```c
	if (dtofix_lab != 0) {
		printf("	.data\n");
		printf(LABFMT ":\n", dtofix_lab);
		printf("	.word 0140021\n");	/* -65536.0 */
		printf("	.word 0100000\n");
		printf("	.word 0\n");
```

(`arch/nd100/code.c`, `e0fb42f`.) They cannot be emitted mid-function
because `cc2` rejects any dot directive other than `.globl` and `.word`
inside a function body. The suite stood at 842 tests, all passing at run
level, and has not moved since.

## 13. What 2.11BSD demanded, and what it had to change about itself

The port repository shows the two trees pushing on each other. On the
compiler's side, the demands arrived as numbered bug reports; from 2026-03-15
their numbers appear in this repository's commit subjects ("bugs 013-016",
`a012316`), and from 2026-05-24 the commits use them outright
("fix #112", `93c07e5`). The kernel and userland teams kept separate
sequences, so the numbers collide: #031, #032, #047, #099, #100, #102, #103
and #115 each name two different bugs in the record
(`pcc-nd100-evidence-index.md`, section 6). This book uses the number as
written in the source it cites.

### 13.1 The port's own account

The port repository carries its own reconstruction, written the same day as
this book (`$BSD211_DIR/docs/bsd-nd100-port-history.md` and
`bsd-nd100-timeline.md`, staged but uncommitted on 2026-09-18). Where it
touches the compiler it is quoted here with its own evidence labels: [V]
verified in git by its author, [C] claimed by a document, [I] inferred.

- The first kernel boot to a banner on the emulator was 2026-03-08, the day
  the sources were imported [C]; tag `v0.0.1`, "kernel boots and interactive
  shell works", on 03-12 [V]; first login prompt with echo on 03-15 [C]
  (`bsd:4b1d6018`). Eleven days after the compiler's first zero-XFAIL state,
  the kernel it compiled was running a shell.
- The `(int)charptr` problem was named "THE #1 PORTING BUG" on 2026-03-14 to
  16, before the compiler changed its meaning on 04-08 [V]. The port's
  handling of character pointers "changed direction ten times in two weeks"
  between 03-17 and 03-31: console bypass, hand-coded syscall stubs,
  compiler-side normalisation, typed word pointers, a reverted attempt to
  change `char *` parameters to `int *` ("callers still push 2 words"),
  explicit casts at every K&R call site, assembly helpers, CodeQL detection,
  stub macro categories, and mechanical diff generation [V]. The final rule,
  that `(anything)char_ptr` is forbidden and root types must be fixed, came
  on 2026-05-31 with `typedef int caddr_t` (`bsd:257a70d1`) and the eight
  char-pointer rules of 06-05 (`bsd:08c78f0d`), after which 178 cast patches
  were deleted as harmful (`bsd:0e595f24`).
- The `ls` saga: a crash "chased for 12+ hours through emulator traces before
  reading ten lines of assembly showed PCC storing through a register struct
  pointer as B-relative" (bug 033, 03-23, this repository's `3998d72`), then
  a hang chased through two retracted linker reports and a retracted
  char-global report to the compiler's `while (*s1++ = *s2++)` loop (bug 034,
  03-29, `0925bad`), and finally to kernel `malloc` writing user data space
  through the alternate page table (03-31) [V].
- Kernel text reached 83,377 words on 2026-04-16, over the 64K limit; the
  linker "had been wrapping silently"; the overlay scheme was chosen and the
  first overlay kernel ran on 04-17 [V]. The per-frame `_ovno` slot at B-2
  followed on 04-19/20 "with a PCC change" (`d23deee` here). On 05-22/23 a
  ring-buffer trace "proves PCC `STD ,B -3` spill clobbers the csav `_ovno`
  slot at B[-2]" and `AUTOINIT` went to 96 (`bsd:ccd0e1fb`, `bsd:57bc64b0`;
  `d18f733` here) [V].
- On 2026-05-12 an intermittent filesystem gate failure "was a PCC store
  elision in `smd_buf_phys` writing kernel text over the superblock"
  (`bsd:03a45112`); the store-through-pointer fix here is `7f0e426` of 05-13.
- The port audited its compiler reports on 2026-05-13: 83 reports, 56 fixed,
  9 open, 5 duplicate, 8 retracted (`bsd:76d01c3d`) [V]. Its reconstruction
  counts 173 toolchain items across compiler, assembler, linker and
  emulator: 117 fixed, 11 open with workarounds, 28 retracted or not a
  toolchain bug, 3 not reproducible, 13 unknown; and notes that bug numbers
  were reused for different bugs "at least fifteen times" [V].
- On 2026-07-19 a six-program corruption family was traced to libc's own
  `__llsh.s` storing scratch words into instruction space, and "the compiler
  report retracted" (`bsd:9c9b8002`) [V]. The compiler fixes of 07-16 to
  07-20 in this repository are separate from that.
- The "kernel team", "userland team" and "PCC team" of the March
  correspondence: the port's history finds nineteen team documents written
  at its root between 2026-03-20 and 03-21 with "[Your name]" placeholders,
  never updated and never referenced, and concludes that "the teams were
  parallel assistant sessions coordinated by pasted messages" [I], with all
  1,602 commits carrying one author [V]. This repository's 336 commits
  likewise carry one author.
- Permanent port-side changes the port session lists beyond those in the
  table below: `typedef int caddr_t` (`kinclude/sys/types.h:39`);
  `malloc`, `calloc`, `realloc` and `sbrk` returning `int`
  (`bsd:9a429c6e`, `bsd:94768099`); the kernel reading three extra
  user-stack words per system call (`usr/src/sys/nd100/trap.c:520-535`);
  `kern_loadword`/`kern_storeword` accessors and `IOV_WADDR`/`CP_WADDR`;
  `getc` routed to `fgetc` (`bsd:a0e3b14c`); `vfprintf`/`vprintf`/`vsprintf`
  taking an `int *` argument list (`bsd:74d0c03a`); the shell's stak kept
  even-word aligned (`bsd:012fa241`); 30 manual kernel diffs. Of the 94
  char-pointer cast diffs, none is referenced by the userland Makefile any
  more; the kernel's auto-generated layer was deleted on 2026-05-31
  (`bsd:90c91dc6`) and 178 cast patches on 06-05 (`bsd:0e595f24`).
- Two compiler blames the port later withdrew: the "regression" first
  attributed to the Zv comparison fix of 03-19 was the port's own `sbrk`
  byte/word bug (planning porting-log 080), and the July "argframe
  collision" report was libc's `__llsh.s` storing scratch words into
  instruction space (`docs/toolchain-bugs/retracted/pcc-bug-argframe-collision.md`;
  `bsd:9c9b8002`).
- The physical machine: the port's history records that the real ND-100
  "has the 74 MB Winchester (card 3041), not the SMD controller the emulator
  had been booted with for five months", which is why the Winchester driver
  became the default on 2026-08-10 (`bsd:85b980e1`) [V]. Whether a compiled
  binary has run on it is not stated.

What the compiler grew because BSD asked:

- The variable frame, the split-I/D prologue, the overlay-number slot, the
  pad word, and re-entrant large frames (section 6): every one of them cites
  a kernel need in its commit.
- `unsigned char` arguments of one word, after the kernel found `char`
  arguments taking zero words (`8/16 = 0`, Bug #031, `3998d72`).
- Char struct members at absolute addresses stored directly (#104).
- PDP-11 struct layout (`ALCHAR 8`, section 4.4), after getty and login
  disagreed with the kernel about `struct sgttyb`.
- The 32-bit `(long)double` (section 12.5), after awk.
- The two-global `char *` comparison that was always false, after m4 and
  spell (`c1fcf5b`, 2026-07-18).
- The `char *[]` element post-decrement that dropped its store, after `pr`
  lost the first character of every file (`7eceab7`, 2026-07-19).

What BSD changed on its side because of the compiler (all in
`$BSD211_DIR`):

- Its own `csav`/`cret` and the helpers, in `usr/src/sys/nd100/mch_csv.s`,
  with leaf functions reading the caller's frame size from `[B-1]` to find
  their arguments.
- Syscall stubs that know a `char *` is two words: `SYSCALL_CP` and
  `SYSCALL_CPCP` in `usr/src/lib/libc/nd100/sys/SYS.h:92-116`. The kernel
  team's report that "indirect calls drop the second argument" was answered
  on 2026-06-06 as a bug in these macros, not the compiler
  (`git:pcc-bug-115-indirect-call-not-pcc-message.md`).
- `nd_putc.c` and `nd_getc.s` replacing the stdio macros, written for a
  reported `_ptr++` bug (#066) that the compiler side could not reproduce and
  attributed to a stale installed binary (`old/worklog-2026-03.md:54-60`).
- `atol.c` written in a different shape from `atoi` because
  `n = n*10 + *p++ - '0'` miscompiled for `long`
  (`usr/src/lib/libc/nd100/gen/atol.c:27-30`).
- `vfprintf.c` forwarding its argument list as one word because `_doprnt`'s
  `int *argp` parameter is one word and a K&R call would otherwise shift the
  list (that file, lines 6-18). This is also the only statement in either
  tree about how variable arguments work: they are walked as an `int *`.
- The `smd.c` and `copyin`/`copyout` changes of section 12.2.
- 94 userland source patches for the two-word `char *` and the cast error,
  50 manual patches (awk, the shell, `ps`, `ptx`, ...), and a `pr.c` patch
  for #128 before it was fixed (`usr/src/bin/nd100/patches/`).
- CodeQL queries written to find the char-pointer byte-offset bug class in
  BSD sources (`bsd:4d6eafe2`).

The port's milestones as its own history records them: first boot to a
banner 2026-03-08 [C]; interactive shell (tag `v0.0.1`) 03-12; first login
prompt 03-15 [C]; first stdio output 03-16 (`bsd:60ad2984`); split I/D
kernel boots to login 04-04 (`bsd:cc76b1fc`); first overlay kernel 04-17
(`bsd:a03d07fe`); exec of `/etc/init` on the overlay kernel 04-24
(`bsd:5bfbfe7d`); kernel at ring 2 with `namei` working 05-06; production
kernel to login and a TAP suite 05-11 (`bsd:da6627c1`); `caddr_t = int`
05-31; interactive shell on the new ABI 06-04; multi-user login over telnet
to a serial port 07-05 (`bsd:cba4794b`, tag `MULTIUSER-OK`); "the first
trustworthy board" 91 of 120 on 07-11 (`bsd:9dbe22cf`; the 92 recorded the
day before was a contaminated multi-boot run, per the port session); then
96, 97, 98, 99, 100 (`bsd:f91b8fa5`, 07-18), 105, and 107 of 120 with zero
red on 07-19 (`bsd:373b2485`), declared the ceiling on 07-20
(`bsd:86104ff9`); both disk controllers at parity 08-10. No
statement in either tree says a compiled binary has run on physical
hardware.

## 14. Where it stands

As of commit `2e825c3` (2026-09-18), from the code and the open items, not
from optimism:

**Works.** The C that 2.11BSD is written in: K&R and prototyped functions,
structs (by value, returned, assigned, through pointers), unions, enums, bit
fields, function pointers, `switch`, inline assembly, 16-bit `int`, 32-bit
`long` with helper-based multiply and divide, 48-bit floating point on the
hardware unit with correct 32-bit conversion, two-word `char *` with
byte-correct arithmetic and comparison, frames of any size, split I/D
safety. 842 tests pass at compile, assemble and run level on the emulator as
of the last recorded run (`old/worklog-2026-07-20.md:59`). Linux and macOS
hosts build it.

**Fragile.** The pass-1 reducer: four hoisting bugs in three weeks, each
fixed by another special case (`in_loop_cond`, `spill_to_temp()`,
`has_funccall()`, `rhs_reads_lhs_base()`). Every frame-layout change forces
regeneration of every `.expected` file (475, 708, 734 and 74 files on four
occasions), and one such regeneration was later found to have baked in a bug
(#107A). The bug-numbering collisions make the record itself hard to read.

**Unimplemented or open.**

- The char-aligned struct copy from a non-zero byte offset, recorded open on
  2026-06-26 (`pcc-nd100-open-items.md` item 1).
- The signed-`char` dereference template emits an invalid instruction
  (item 2).
- `d[j+1] = d[j]` on an array of structs (item 3).
- `unsigned long %` calls a helper named `ulmod` that exists in neither this
  tree nor the port's libc directory that was checked; `unsigned long /`
  uses the signed helper (`arch/nd100/local.c:945-957`; `table.c:1509`).
- `long long` has a size and no templates (`grep -c TLONGLONG arch/nd100/table.c`
  is 0).
- A constant-index store into a local `char` array expands to sixteen
  `rdcr dt; rinc dx` pairs (`tests/nd100/85_char_ptr_arg.expected`).
- Three `XXX` markers remain from the skeleton: `code.c:244` ("fix
  genswitch"), `macdefs.h:159` ("char *" on `PCLASS`), `local2.c:2240`
  ("should this go away now?" on `shtemp()`), plus two `FIXME long distance`
  aborts in the peephole optimiser (`cc2.nd100.c:479,549`).
- The cc2 improvement plan of March (`old/pcc-optimize-plan.md`) was never
  started.
- The runtime `Makefile` lists ten of the seventeen helper sources.

## 15. Evidence appendix

Claims by chapter, with the commit, file or document that supports each.
External web sources are listed once at the end.

**Chapter 1.** Origin and the four stated reasons for PCC:
`$BSD211_DIR/docs/bsd-nd100-port-history.md` section 2 and
`$BSD211_DIR/docs/history/planning-repo/porting-log/001-toolchain-foundation.md`
(the planning repository itself is outside both trees). ND-100 date, word size, microcode, Nord-10 compatibility,
Sintran III: en.wikipedia.org/wiki/ND-100. Norsk Data 1967/1992, Oslo, PLANC
as system language: en.wikipedia.org/wiki/Norsk_Data. NPL and Sintran III's
core: en.wikipedia.org/wiki/Nord_Programming_Language. PLANC targets:
en.wikipedia.org/wiki/PLANC. 2.11BSD release, split I/D, overlays:
gunkies.org/wiki/2.11BSD and wfjm.github.io/home/211bsd. PCC authorship, V7,
4.4BSD, 1980s dominance, 2007 revival:
en.wikipedia.org/wiki/Portable_C_Compiler. Octal output:
`tests/nd100/00_return_zero.expected`. PCC version: `configure.ac:5`,
`DATESTAMP`, `CVS/Root`. Port start: `bsd:20d25e6a`.

**Chapter 2.** `1a066c6`; `arch/nd100.tgz`; `arch/CVS/Entries`; `$Id$`
lines; skeleton `macdefs.h:48,42-43,53,87,94`; skeleton `local2.c:48-62`;
skeleton `table.c` `!!!!` lines 346-502; skeleton `cc2/cc2.nd100.c:1`;
`arch/nd100/README`; current sizes by `wc -l` and `grep`.

**Chapter 3.** `old/nd100-codegen-strategy.md:112-215`; `macdefs.h:145-166`;
`old/worklog-2026-05-23.md:89-91`; `old/nd100-large-frames.md:3-9`;
`lib/nd100/csav.s`; `old/nd100-codegen-strategy.md:1030-1107`;
`old/nd100-assembler-fixes.md:2001-2043`; `f0e9964`; `724cf78`;
`old/pcc-bug-121-char-truncate.md:19-35`; `old/worklog-2026-07-20.md:14-27`;
`old/nd100-stack-frames.md:42-128`.

**Chapter 4.** `macdefs.h:48`; `old/nd100-byte-pointer-strategy.md:416`;
`old/nd100-challenges-explained.md:1531-1539`; `tests/nd100/85_char_ptr_arg.*`;
`old/nd100-compiler-challenges.md:182-191`; `4e172a0`; `0bd634b`;
`old/nd100-assembler-fixes.md:1048-1059`; `bsd:6d2259ee`;
`old/ai-chat.md:1038-1101,1433-1467`; `e28018a`; `5cd69c4`; `fffd6c2`;
`675b73f`; `a4b383b`; `old/worklog-2026-04.md:232-259`; `bsd:b5d63578`;
`53b2974`; `8ebfe34`; `$BSD211_DIR/usr/src/bin/nd100/patches/`;
`git log -G'define\s+ALCHAR'`; `bbf1b82`; `bc2d012`; `5849ad3`;
`old/worklog-2026-05-23.md:50-97`; `e30bc1e`; `6b9207b`; `f10b6e5`;
`git:pcc-bug-127-compact-loop-message.md:10-22`;
`old/nd100-assembler-fixes.md:2756-2761`;
`old/pcc-bug-charstruct-copy-byte-offset-src-regression.md`.

**Chapter 5.** `macdefs.h:145-166`; `old/nd100-codegen-strategy.md:69-108`;
`341e40e`; `c51531b`; `a30e77d`; `31e326e`; `7545850`; `fe961e0`; `f93d180`;
`1ac2931`; `arch/nd100/local.c:1927-1930,1961-2300`; commit counts by
`git log --oneline -- <file> | wc -l`.

**Chapter 6.** skeleton `local2.c:48-62`; `4e172a0`; `1c53ebb`; `f0e9964`;
`d23deee`; `0d538ab`; `d18f733`; `e69fec8`; `old/worklog-2026-05-23.md:23-40`;
`lib/nd100/csav.s`; `arch/nd100/local2.c:104-116,149-222,270-284`; `04f868d`;
`06043b5`; `724cf78`; `old/nd100-large-frames.md:149-175`;
`git diff --stat 1a066c6 HEAD -- mip`.

**Chapter 7.** `05310aa`; `341e40e`; `old/nd100-assembler-fixes.md:1084-1137`;
`tests/nd100/00_return_zero.expected`.

**Chapter 8.** `old/nd100-assembler-fixes.md:10,18-259`;
`old/nd100-compiler-challenges.md:1272-1461`; `4e172a0`; `9202e40`;
`2019269`; `4d5cdf4`; `3013955`; `05310aa`; `1f3b57c`; `0bd634b`; `341e40e`;
`d5b5f0c`; `6026c3f`; `arch/nd100/BUGS.md`; `git log` for the gap.

**Chapter 9.** `0365da8`; `git:LONG_IMPLEMENTATION_STATUS.md:26-30,100`;
`git:LONG_INVESTIGATION_REPORT.md:57,71-72`; `git:LONG_SUPPORT_PLAN.md:12-13`;
`3a4f0ae`; `16e2e1c`; `git:AUTONOMOUS_FIX_PLAN.md`; `561da87`;
`tests/nd100/151_long_ge.expected`; `2d88fc6`;
`old/nd100-assembler-fixes.md:1758,1898-1930,2001-2043,2092-2141`; `500a4dd`;
`git:pcc-bug-124-long-uminus-divisor-message.md:61-68`.

**Chapter 10.** `old/ai-chat.md:63-98,197-238,300-340`; `4fcd294`;
`2d9a717`; `14312a3`; `997f783`; `a75d303`; `61ef80d`; `22d20a2`; `0461acf`;
`8d81373`; `bsd:99f4cb68`; `bsd:ec30b029`; `fe962f1`.

**Chapter 11.** `abcdf8f`; `old/worklog-2026-04.md:61-84`; `570eb89`;
`011d1e6`; `old/worklog-2026-05.md:5-48,52-66`; `c9b1b40`; `b430e59`;
`d18f733`.

**Chapter 12.** 12.1: `old/nd100-assembler-fixes.md:2001-2043`; `18d2307`;
the old project notes "STD/LDD". 12.2: `old/worklog-2026-04.md:171-192,232-259`;
`675b73f`; `a4b383b`; `bsd:b5d63578`; `bsd:07bc0917`; `d032a20`. 12.3:
`267fb62`; `old/pcc-bug-121-char-truncate.md`. 12.4: `f22d799`; `54f92ea`;
`942af31`; `bf9b27e`; `e69fec8`; `old/worklog-2026-05-31.md:58-68`;
`arch/nd100/local.c:1833`. 12.5: `old/pcc-bug-130-double-to-long-16bit-dnz.md:54-61`;
`old/pcc-bug-131-double-to-long-regression-dp-fnum.md:93-98`; `e0fb42f`;
`old/worklog-2026-07-20.md`.

**Chapter 13.** `$BSD211_DIR/docs/bsd-nd100-port-history.md` sections 2,
6 (phases 2-3), 7.1, 7.2, 12, 13 and `$BSD211_DIR/docs/bsd-nd100-timeline.md`
(both staged, uncommitted drafts on 2026-09-18);
`$BSD211_DIR/docs/history/planning-repo/porting-log/001-toolchain-foundation.md`;
`bsd:b42bbe44`, `bsd:96716aa7`, `bsd:4b1d6018`, `bsd:257a70d1`, `bsd:08c78f0d`,
`bsd:0e595f24`, `bsd:cc76b1fc`, `bsd:a03d07fe`, `bsd:5bfbfe7d`, `bsd:da6627c1`,
`bsd:ccd0e1fb`, `bsd:57bc64b0`, `bsd:03a45112`, `bsd:76d01c3d`, `bsd:9c9b8002`,
`bsd:cba4794b`, `bsd:9dbe22cf`, `bsd:f91b8fa5`, `bsd:373b2485`,
`bsd:86104ff9`, `bsd:85b980e1`, `bsd:ba6207ba`, `bsd:069f4b60`,
`bsd:2e852d16`, `bsd:558832d4`, `bsd:439924f1`, `bsd:4fb5490c`,
`bsd:9a429c6e`, `bsd:94768099`, `bsd:a0e3b14c`, `bsd:74d0c03a`,
`bsd:012fa241`, `bsd:90c91dc6`, `bsd:9c9b8002`; the port session's written
answer of 2026-09-18 (paths under `$BSD211_DIR/docs/toolchain-bugs/` and
`docs/history/`, all staged and uncommitted there); `a012316`; `93c07e5`; `pcc-nd100-evidence-index.md` section 6;
`3998d72`; `011d1e6`; `5849ad3`; `c1fcf5b`; `7eceab7`;
`$BSD211_DIR/usr/src/sys/nd100/mch_csv.s`;
`$BSD211_DIR/usr/src/lib/libc/nd100/sys/SYS.h:92-116`;
`git:pcc-bug-115-indirect-call-not-pcc-message.md`;
`$BSD211_DIR/usr/src/lib/libc/nd100/stdio/nd_putc.c`, `nd_getc.s`,
`gen/atol.c:27-30`, `stdio/vfprintf.c:6-18`; `old/worklog-2026-03.md:54-60`;
`$BSD211_DIR/usr/src/bin/nd100/patches/`; `bsd:4d6eafe2`; `bsd:60ad2984`;
`bsd:af32cda4`; `0925bad`; `bsd:76fb22e1`; `$BSD211_DIR/docs/PORT-STATUS.md`;
`bsd:6f4a2b17`; `bsd:0d5c45a6`.

**Chapter 14.** `old/worklog-2026-07-20.md:59`; `pcc-nd100-open-items.md`;
`arch/nd100/local.c:945-957`; `table.c:1509`; `tests/nd100/85_char_ptr_arg.expected`;
`code.c:244`; `macdefs.h:159`; `local2.c:2240`; `cc2/cc2.nd100.c:479,549`;
`old/pcc-optimize-plan.md`; `lib/nd100/Makefile`.

**External URLs.** https://en.wikipedia.org/wiki/ND-100 ,
https://en.wikipedia.org/wiki/Norsk_Data ,
https://en.wikipedia.org/wiki/Nord_Programming_Language ,
https://en.wikipedia.org/wiki/PLANC ,
https://en.wikipedia.org/wiki/Portable_C_Compiler ,
https://gunkies.org/wiki/2.11BSD , https://wfjm.github.io/home/211bsd/ .

## 16. Open questions for the maintainer

1. The port's planning repository dates the decision to 2025-10-10, says
   "Anders is developing ND-100 backend" the same day, and dates the
   toolchain work to "2024 - February 2026". What was agreed with Anders
   Magnusson, and when? Was his 2021-2023 skeleton written for this project
   or for something earlier?
2. The only statement about a real machine in either tree is that "the
   ND-100 this port is being brought up on has the 74 MB Winchester
   controller" (`bsd:85b980e1`). Which ND-100 family member is it, and has
   any compiled binary run on it? Every run-level statement names the
   emulator.
3. Why was the 16-bit encoded byte pointer of the February analyses never
   attempted?
4. The `nd-bsd` boot-chain repository has commits from 2026-02-19
   (per the port's history). Is that the whole of what happened between
   02-19 and 03-07 on the compiler side? And between 06-26 and 07-16?
5. Fix #41 (2026-03-07): what was the real cause of the failing loop tests?
   The closing report says a rebuild fixed it and the only code change was
   the cxxcom exclusion.
6. Fix #43 is "other LLM's suggested fix"; Fix #42 credits "ChatGPT's
   analysis"; `old/ai-chat.md:4` says the correspondence was "collected from
   AI-assisted development sessions"; the port's history concludes the
   "teams" were parallel assistant sessions. Does the book say this in so
   many words, and does it name the tools?
7. Commit `61ef80d` removes "failed sort/spline fix attempts". What were
   they?
8. "The kernel team" committed `d18f733` directly. The port's history
   infers the teams were parallel sessions of one author. Is that right,
   and did any other person take part?
9. Is the char-aligned struct copy regression of 2026-06-26 still open?
10. Who provides `ulmod`?
11. Was the qsort crash of 2026-06-06 ever explained?
12. Was `ALCHAR` 16 on 2026-02-14 a deliberate layout choice or a workaround?
13. The 94 charptr patches are no longer referenced by the port's userland
    Makefile (port session, 2026-09-18). Should the directory be removed, or
    is it kept as a record?
14. What is the "RetroCore (C#) emulator" of Fix 48, and where is it?
15. Does the book keep the three bug-numbering systems as written, or
    renumber with a crosswalk?
16. The proposed introduction placed Norsk Data at "Østensjøveien". No source
    for that was found; Skullerud (Olaf Helsets vei) and Gamle Enebakkvei are
    what searches return. Which address, and from where?
17. The proposed introduction says "C came to the ND world late, as a guest".
    Is there a source for when Norsk Data first offered a C compiler?
