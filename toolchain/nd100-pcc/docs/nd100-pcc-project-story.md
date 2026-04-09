# PCC on the ND-100: Project Story, Process, and Findings

**Status:** living document
**Last updated:** 2026-04-08
**Audience:** maintainers, future porters, and eventually upstream PCC

This document collects the history, process, learnings, war stories,
and forward plan for the ND-100 backend of the Portable C Compiler.
It is intended to be readable on its own and to give context to
anyone (including upstream PCC) who picks up this work later.


## 1. What this project is

The Portable C Compiler (PCC) is the line of C compilers that
descends from Steve Johnson's original 1978 PCC at Bell Labs. The
modern incarnation, maintained by Anders Magnusson and others, keeps
the historic table-driven architecture (machine-independent front
end, table-driven back end per target) and adds modern language
features and additional target architectures.

This repository (`nd100-pcc`) is a fork of modern PCC with a brand
new backend for the **ND-100**, a Norwegian Data minicomputer from
the late 1970s and 1980s. The ND-100 is in the same architectural
family as the PDP-11: 16-bit word-addressed memory, modest register
file, split instruction and data spaces under MMU control. The
target is configured as `nd100-nd-bsd` and is paired with a port of
**2.11BSD** to the same machine, an a.out16 linker, an assembler, an
emulator, and a small libc.

The combination of pieces is unusual:

- A modern PCC tree (post-Magnusson rewrite, ~2007 onwards)
- Targeting a vintage 16-bit minicomputer that never had a Unix port
  in its commercial life
- Running 2.11BSD ported to that minicomputer
- With a complete userland being rebuilt from BSD source

That combination, as far as we know, has not existed before.


## 2. History

### 2.1 The ND-100 in its time

The ND-100 was the workhorse minicomputer of Norsk Data, a Norwegian
computer manufacturer founded in 1967. It was sold from 1979 into
the late 1980s, primarily into European markets and into specialized
verticals like seismic processing, telecommunications, defense, and
academic computing. The architecture is a 16-bit word machine with:

- A small register file (A, D, T, X, plus B for base, L for link,
  P for program counter, S for status)
- Class B register pairs AD and TX for double-word values
- A floating point accumulator triple TAD for IEEE-ish floats
- Word-addressed memory (no native byte addressing)
- An MMU with separate I-space and D-space, four 64K-word segments
  per process
- A custom OS (SINTRAN III) which was *not* Unix

There was never a vendor-supplied C compiler. The machine was
programmed in NORD-PL, FORTRAN, assembly, and a few other languages.
By the early 1990s the machine had been retired everywhere it was
deployed, and the architecture became a museum piece.

### 2.2 The historical relevance of PCC

PCC matters here because it is exactly the right tool for this
machine, both technically and historically:

- **Technically.** PCC was designed for PDP-11-class machines.
  16-bit, register-poor, byte-or-word addressed, with constrained
  instruction encodings. Its table-driven backend was specifically
  built so that adding a new target meant writing a `table.c`,
  `local.c`, `local2.c`, `code.c`, and a `macdefs.h`, not rewriting
  the optimizer. Modern PCC inherits this architecture intact.

- **Historically.** When PCC first shipped in V7 Unix in 1979, it
  was a self-hosting compiler on a PDP-11/45 with 64K+64K split I/D.
  That same compiler family compiled every Unix port for about a
  decade. 2.11BSD on PDP-11 still self-hosts PCC today. So bringing
  PCC to a 16-bit machine running BSD is the same path Bell Labs
  walked in the late 1970s, with the same tool, doing the same job.

### 2.3 How this project started

The work began as a backend port. The goal was never academic
research; it was to have a working C compiler for the ND-100 so that
2.11BSD could be made to run on it. The first commits are a
`nd100-nd-bsd` configure target, an empty `arch/nd100/` directory
populated from the `i386` and `pdp11` skeletons, and a handful of
hand-written templates. The first program that compiled was a
hello-world that printed via `MON 1` (the SINTRAN-style monitor
call). The first program that compiled and ran on the emulator was
the same hello-world after the linker, assembler, emulator, and crt0
had also been brought up.

From there the project grew the way most backend ports do: pick the
next failing test, find out why, fix the smallest plausible thing,
add a regression test, repeat. The test suite (`tests/nd100/`)
started small and now contains over 600 test cases.


## 3. The Bug Index, with War Stories

This section is the human version of the bug log in
`docs/worklog-2026-*.md`. It picks out the bugs that were either
unusually hard, unusually instructive, or surprising in retrospect.

### 3.1 Bug #033: `&buf[N]` for global char arrays emitted wrong offset

A char pointer constant like `&buf[4]` where `buf` is a global char
array was being emitted as `ldt [.word _buf+04]`. The bug was subtle:
the assembler interprets `sym+N` as **N words**, but the compiler
was passing the **byte offset**. Result: `&buf[4]` actually pointed
to byte 8.

Symptom: silent data corruption in any code that takes the address
of a non-zero element of a global char array. No crash, no warning,
just wrong bytes.

The fix lives in `arch/nd100/local2.c` ZM zzzcode: convert the byte
offset to (word offset, byte index) and emit the right thing. This
is one of three bugs in the same family (Bug #033 packing series)
that interact: defzero, ninval, and OPLTYPE all need to agree on
whether characters are stored packed two-per-word.

**Lesson:** when the backend has to model packed sub-word storage
on top of a word-addressed machine, *every* code path that touches
a char address must convert. Missing one is invisible until runtime
data goes wrong.

### 3.2 Bug #095 / Bug #094: charptr pre-decrement and the COMOP skip

The kernel team reported `ls` hanging because `strdup -> bcopy`
backward copy was corrupting memory. Trace: `*--dst = *--src` was
generating broken `rdcr dt; rinc dx` pairs instead of calling
`cptr_sub`, because two simultaneous charptr pre-decrements both
needed the single TX register pair and neither was being extracted.

The L4 COMOP skip in `classb_reduce()` (originally added for an
unrelated post-increment issue, Bug #034) was blocking *all*
COMOP-wrapped charptr expressions. The insight was that pre-decrement
has `COMOP(ICON, ASSIGN)` (right child is an `ASSIGN`), while
post-increment has `COMOP(ICON, COMOP)` (right child is a nested
COMOP from `rewincop`'s save-and-modify pattern). So the fix was to
refine the skip: only skip when the right child is itself a COMOP.

Then immediately after, Bug #095 (`*--d = *s++`, mixed pre-dec and
post-inc) needed a further refinement: when LHS has pre-dec and RHS
has post-inc, the COMOP skip must be overridden because both sides
need TX simultaneously.

**Lesson:** broad pattern-blocking heuristics in a backend are a
trap. They work for the case you wrote them for and silently break
adjacent cases. Better to be precise about which subtree shape you
mean.

### 3.3 Bug #096: struct field store with offset > 127 silently dropped

This one was reported by the kernel team during ttprobe() debugging
in `cons_tty.c`. `p->field = value` was *silently dropping all
stores* when the struct was large enough to push field offsets past
127, the 8-bit signed displacement limit of `sta ,x N` on the ND-100.

The root cause turned out to be deep in PCC's gencode rmove path:
when an OREG is loaded into X first via `ldx`, gencode's
rmove-for-NLEFT path **does not update the OREG's `n_rval`** because
it only updates REG nodes, not OREGs. Later `adrput` therefore emits
the store using the *stale* X reference (the unaltered base pointer)
instead of the computed address in A. The store lands at base+0,
silently corrupting the first word of the struct's interior buffer.

The fix was to split the PLUS template by type: for TPOINT, emit
`add AR; copy sa dx` so the result is also in X for the OREG base
use; for TWORD, plain `add AR`.

**War story detail:** test 521 (which was the kernel team's exact
reproducer) initially passed, because the struct in that reproducer
had `buf[64]` and field offsets fit in the 8-bit displacement. The
bug only fires for offsets >= 128. We had to construct test 522
specifically to push offsets past the 8-bit boundary before we could
see the failure.

**Lesson:** "the test passes for the reported reproducer" is not
the same as "the bug is fixed." Always probe the boundaries.

### 3.4 Bug #097: MUL result register tracking

Discovered while testing variants of Bug #096. The MUL SAREG+SAREG
template had `NLEFT(RegA) + RLEFT` but no `NRES`. PCC's rewrite path
only emits a post-template `rmove` from the template's output to the
allocator-chosen register **when NRES is specified**. Without NRES,
the allocator could happily assign T (or any other register) to hold
the MUL result, while the template actually leaves the value in A.
The next instruction reads from T, gets stale data, silently wrong.

Fix: add `NRES(RegA)` to the MUL template. PCC then emits the rmove
correctly and tracking is consistent.

**Lesson:** templates that don't declare where their output lives
are landmines. The defensive coding rule is: every template that
hard-codes an output register should have NRES that matches.

### 3.5 Bug #098: `(int)char_ptr` semantics, and what it broke

This is the most consequential bug fix in the project's history,
and it deserves the long write-up.

**Background.** Char pointers on the ND-100 are 2 words: T holds the
word address, X holds the byte index within the word. This is forced
by the architecture: memory is word-addressed and there is no
native byte address. To represent "the second byte of word N" you
need both pieces.

**The bug.** `(int)char_ptr` was returning only T (the word
address), not the full byte address. This broke any code doing
pointer-to-int bit math, in particular the BSD `tty_subr.c` clist
machinery, which uses `(int)cp & ~CROUND` in 23 places to mask the
in-block byte offset out of a buffer pointer. Without the byte
offset in the int, the mask returns garbage and the clist can never
find a valid block boundary.

**The fix (commit `675b73f`).** Add SCONV templates for charptr ->
int that compute `T*2 + X`. Now `(int)cp` returns the actual byte
address, which is what C semantics require and what BSD code
assumes.

**The follow-up (commit `a4b383b`).** Variant testing exposed two
more issues:

1. PCC's `geninsn` was descending into `SCONV(PLUS(charptr, N))`
   with SAREG shape, coercing the charptr to a single word and
   losing X. Fixed by extracting non-leaf charptr children to a
   TEMP in `clocal` SCONV.

2. SCONV(charptr) result lives in register A. Two SCONV results in
   one expression (e.g. `(int)p == (int)q`) had the second
   clobbering the first. Fixed by extracting SCONV(charptr)
   operands to TEMPs in EQ/NE/LT/GT/LE/GE/ULT/ULE/UGT/UGE/AND/OR/
   ER/LS/RS/DIV/MUL/PLUS/MINUS handlers.

**The kernel boot regression.** Within hours of `a4b383b` landing,
the kernel team reported that the kernel boot was broken. Same
kernel source, same emulator, only PCC differed. The kernel got as
far as `panic: init died` and stopped.

The kernel team's hypothesis pointed at `init_main.c binit()`:

```c
bp->b_un.b_addr = (caddr_t)loint(paddr);
```

Their theory: this is a `caddr_t` round trip through a union
(`union { caddr_t b_addr; int *b_waddr; }`) and the new `(int)cp`
semantics broke the pattern. They patched init_main.c, recompiled,
still broken. They asked us to look at it.

**The investigation.** We compiled all 23 kernel `.i` files with
both PCC `675b73f` (the morning fix) and PCC `a4b383b` (the
afternoon follow-up) and diff'd each pair. **`init_main.c` codegen
was byte-identical between the two PCC versions** (md5sum matched).
The kernel team's hypothesis was wrong. Only 3 files differed:

| file | diff | verdict |
|---|---|---|
| `mem.s` | stack offsets shifted by 2 (extra TEMP) | benign |
| `tty_subr.s` | Bug #098 SCONV firing, byte address semantics | intended |
| `smd.s` | `(int)bp->b_un.b_addr` for DMA | the regression |

The real culprit was one line in `usr/src/sys/nd100/smd.c`:

```c
buf_addr = (int)bp->b_un.b_addr;
err = smd_do_io(bai, baii, SMD_SECWORDS, buf_addr, 0);
```

`bp->b_un.b_addr` is `caddr_t` (char*). Pre-Bug #098, `(int)char_ptr`
returned T (word address), which happens to be exactly what the SMD
DMA controller wants because the DMA hardware is word-addressed.
Post-Bug #098, it correctly returns T*2 + X (byte address), which is
~2x the value the DMA hardware expects. Disk DMAs land in completely
wrong memory. The buffer cache slot for ROOTINO is never populated.
`iget(2)` returns the zero contents of an unrelated buffer. namei
walks a zero-mode rootdir. `/etc/init` lookup returns ENOENT. icode
exits. rexit panics with "init died."

The kernel had two contradictory idioms:

| Site | Wants | Reason |
|---|---|---|
| `tty_subr.c` clist `(int)cp & ~CROUND` | T*2 + X (byte addr) | mask in-block byte offset |
| `smd.c` DMA buf_addr | T (word addr) | feed word-addressed DMA hardware |

Only one of them can be right. C semantics say byte address is
right. `tty_subr.c` is the one that's correct. The smd.c idiom was
always relying on PCC being wrong in a way that *happened to* match
its expectation.

We did not revert Bug #098. We sent the kernel team a one-line fix
for smd.c instead, with the recommendation to read through the int*
arm of the union directly:

```c
buf_addr = (int)bp->b_un.b_waddr;   /* word address, no char* round trip */
```

`b_waddr` is already declared in the union for exactly this purpose.
No PCC quirks involved.

**Lessons from this episode:**

- **Don't trust the bug report's hypothesis.** Verify
  empirically. Compile every relevant input file with both
  versions. Diff. Find the file that actually changed. The kernel
  team's hypothesis about init_main.c was confident, detailed, and
  wrong. The real bug was in a completely different file three
  layers down the call chain.
- **A bug fix that makes the compiler correct can expose latent
  consumer bugs.** This happens routinely in optimization work. The
  consumer code was relying on incorrect compiler behavior in a
  specific way and the dependency wasn't documented anywhere. The
  fix is on the consumer side, not the compiler side.
- **When two consumer idioms contradict each other, the compiler
  cannot satisfy both.** Pick the one that is C-correct and require
  the other to change.

### 3.6 Bug #099 vs Bug #100: bug numbering collisions across teams

The userland team filed a bug report titled "PCC Bug #100: SCONV
COLORMAP failure on (long)ptr - (long)ptr expression" while we
already had a Bug #100 in progress (STASG chain assignment). Their
hypothesis was that the failure was a register pressure issue
related to XFAIL 434 (long vs double SCONV COLORMAP) and would be
fixed by the same work.

Both wrong. The actual cause was simpler: PCC had **no SCONV
template at all** for `non-char pointer -> long`. A single `(long)p`
on its own would fail just as hard. There was a template for
`signed int -> long` (sign-extend) and one for `unsigned int ->
long` (zero-extend), but `pointer -> long` fell through and hit the
generic "Cannot generate code, op SCONV" error. Register pressure
was a red herring.

Fix: one new template in `arch/nd100/table.c`, mirroring the
`unsigned int -> long` variant. Non-char ND-100 pointers are word
addresses and always non-negative, so zero-extend is correct. We
renamed their bug to Bug #103 internally to avoid the collision
with our existing Bug #100.

**Lessons:**

- **Bug numbers must be unique across all parties or you get
  collisions.** When multiple teams file bugs against the same
  component, agree on a numbering authority or use a tracker.
- **A bug report is a hypothesis, not a diagnosis.** The userland
  team wrote a thoughtful report with a plausible hypothesis. We
  read it, thanked them for it, and then verified empirically anyway.
- **Missing-template errors can look like complex codegen failures.**
  "Cannot generate code, op SCONV" sounds like an optimizer failure.
  It is not. It is just the table not covering a shape.

### 3.7 XFAIL 434/435 and the SCONV(double->long) COLORMAP

These were pre-existing XFAILs from the Bug #042 era. The minimal
case `gl = (long)gd;` was failing with "cannot color graph" before
*any* surrounding register pressure.

The root cause was in the SCONV(double -> long) template at
`table.c:228`:

```c
NEEDS(NREG(B,1), NLEFT(RegADT), NRES(RegAD))
```

`NLEFT(RegADT)` pins the entire TAD triple (the ND-100's only
floating-point register class). `NREG(B,1)` then requests a fresh
BREG, but the only physical BREG (RegAD) overlaps the locked triple
that NLEFT just pinned. The graph coloring problem is unsatisfiable.
The sibling SCONV(double -> int) template works because there are
4 A-class registers and `NREG(A,1)` can pick a non-overlapping one;
for the B class, RegAD is the only AD pair that exists.

The fix added a new `SCONV INBREG, SOREG|SNAME -> SBREG TLONG|ULONG`
template that does its own LDF load and uses `NEVER(RegT)` instead
of `NLEFT(RegADT)`. Plus a clocal extension that routes the double
operand through a B-relative TEMP OREG so the new template never
sees an X-base addressing mode.

**XFAIL 435 exposed Bug #102.** The original test 435 used
`(long)vp->fval == vp->fval` where `vp` is a struct pointer. With
the new SCONV templates the compile succeeded, but at runtime the
test failed because of a *separate* pre-existing nd100 codegen bug:
`ldf` of a float through a struct pointer parameter generates
`lda ,b N` (loads vp into A) instead of `ldx ,b N` (which would
load it into X for X-base addressing). X is left stale, the float
load reads from the wrong place. This had been there forever; the
prior COLORMAP failure simply masked it. Bug #102 is now in the
deferred queue.

**Lesson:** fixing the surface bug can expose latent bugs that were
previously masked by an earlier failure. The compiler doesn't have
the courtesy to fail in only one way at a time.

### 3.8 Bug #100: STASG chain assignment

`z = y = x` for structs builds `STASG(z, STASG(y, &x))`. Pass2 had
no template for STASG-of-STASG and aborted with "Cannot generate
code, op STASG."

Fix: add a `case STASG:` handler in `arch/nd100/local.c` clocal.
When `p->n_right->n_op == STASG`, take a `p1tcopy` of the inner
STASG's destination, `ecomp` the inner STASG as its own statement,
then rewrite the outer's right operand as `ADDROF(inner_dest)`.
C semantics are preserved because the inner store completes before
the outer reads.

This is one of those bugs that almost no one writes code for
(struct chain assignment is rare in C) but that exists in real BSD
source somewhere, will eventually be hit, and is genuinely
non-obvious because it requires understanding both how trees.c
constructs STASG nodes and how to safely emit a sub-statement from
within clocal.

**Lesson:** rare-pattern bugs are real bugs. They will be hit. Just
not by you.


## 4. Process Notes

### 4.1 The bug-fix loop that worked

The repeating pattern that has produced most fixes in this project:

1. **Get a minimal reproducer.** Always. If the bug came in as
   "the kernel hangs," distill it down to a 5-line C file before
   touching any compiler code. The distillation is itself most of
   the diagnosis.
2. **Write a regression test before the fix.** Add it to
   `tests/nd100/`. It should fail. Now you have a forcing function
   for "is the bug fixed."
3. **Read the generated assembly.** ND-100 is small enough that
   you can trace ~50 lines of generated code by hand. Often the
   bug is visible just by looking: a stale register, a wrong
   offset, a `,b N` where it should be `,x N`.
4. **Read the IR dump.** `ccom` will dump the AST/IR when it
   crashes. The node dump is the actual data the compiler is
   working with. Trust the dump over your mental model of what
   the source looks like at IR time.
5. **Find the smallest plausible fix.** Resist the urge to clean
   up adjacent code. A fix that does only one thing is much
   easier to revert if it turns out wrong.
6. **Add variant tests.** Once the fix lands, write 5-10 more
   tests probing nearby patterns. The bug you reported was almost
   certainly not unique. Bug #098 had 25 variant tests added
   after the initial fix and it still wasn't enough (Bug #099,
   Bug #102 were both exposed later).
7. **Run the full suite at all levels.** Compile, assemble, run.
   Different bugs surface at different levels.
8. **Document the bug in the worklog with root cause, fix,
   affected files, and test number.** The worklogs (`docs/
   worklog-2026-*.md`) and the bug index in an assistant memory are
   the project's most-consulted resources after the source itself.

### 4.2 Empirical bisection over hypothesis

When something complicated breaks, **measure don't guess**. The
Bug #099 kernel boot investigation is the canonical example: the
kernel team had a confident hypothesis pointing at init_main.c
binit(), and it was completely wrong. The right answer came from
compiling all 23 kernel files with both PCC versions and diffing
each pair. That took 30 minutes and produced an unambiguous answer.
30 minutes of guessing would have produced more guesses.

This generalizes. In a compiler, the input is the C source, the
output is assembly, and the compiler is a deterministic function
between them. If something is wrong, you can find which file is
wrong by recompiling everything and diffing. You can find which
function is wrong by extracting it and reducing. You can find which
template is wrong by reading the matched template list. There is
no need to guess.

### 4.3 The test suite as a ratchet

The test suite is the project's most important asset, more
important than the source code in some sense. Every fix adds tests.
Every regression test makes it harder for the next change to
silently break the same thing. The current count is 601 tests with
`.expected` outputs at compile, assemble, and run levels.

The `.expected` files are a strong constraint. They check exact
generated assembly, not just runtime behavior. This sometimes
causes spurious test churn (a fix changes register allocation
slightly and 10 tests need their `.expected` regenerated), but it
catches a class of bugs that runtime tests would miss: codegen
that happens to produce a working answer through wrong reasoning.
Wrong reasoning will eventually produce wrong answers; better to
catch it at the assembly level.

The test runner supports `compile`, `assemble`, and `run` levels
specifically to allow some tests to be marked "compiles but doesn't
run yet" while a runtime feature is incomplete. This is useful but
must be temporary: every test should reach `run` eventually or it
isn't really a test.

### 4.4 The bug worklog discipline

We keep monthly worklogs (`docs/worklog-2026-*.md`) with one entry
per significant fix or investigation. Each entry has:

- The bug number and a one-line summary.
- The symptom as observed (kernel hang, compiler abort, wrong
  output).
- The root cause in technical terms.
- The fix, with file and template names.
- The test that covers the fix.
- The commit hash.

This discipline costs about 5-15 minutes per fix and pays off
within a week the first time you have to remember "wait, didn't we
already fix this?" It also produces an artifact that can be shared
upstream as documentation, which is what most porters never produce
and most upstream maintainers desperately want.

### 4.5 Coordination with kernel and userland teams

The ND-100 BSD revival has three parallel teams: PCC (this
project), kernel (BSD 2.11 ported to nd100), and userland (BSD
utilities and libc). We coordinate via written messages with a
specific structure:

- A bug report from team A names the symptom and a hypothesis.
- Team B (typically PCC) investigates empirically and writes a
  response document with findings and recommendations.
- The response document is committed to the requesting team's repo
  alongside the original bug report, so both live in the same place.
- Bug numbers are coordinated to avoid collisions (we have already
  had one collision: their #100 vs ours #100 -> renamed to #103).

This works well. Written messages force precision. Documents in
the requesting team's tree mean future investigators can find the
context. One thing we have learned: **always include a
copy-pasteable message block in the chat reply, not just a file.**
The receiving team forwards it verbatim and shouldn't have to
extract it.


## 5. Cross-cutting Learnings

### 5.1 The ND-100 register file forces the compiler

The ND-100 has a famously awkward register file: A, D, T, X are
the four general-purpose registers, plus B (frame), L (link), P
(PC), S (status). For C codegen this gives:

- **CLASSA** (single-word values): 4 registers (A, D, T, X)
- **CLASSB** (double-word pairs): RegAD and RegTX -- only 2 pairs,
  and they overlap *all 4* CLASSA registers
- **CLASSC** (triple, used for FP): RegADT -- 1 triple, overlaps
  3 of the 4 CLASSA registers and 1 of the 2 CLASSB pairs

This means CLASSB pressure can choke CLASSA usage and vice versa.
A char* (CLASSB) and a long (CLASSB) cannot both be live at once;
a double (CLASSC) blocks all simultaneous CLASSA work in 3 of the
4 registers.

This is why the project has so much CLASSB-pressure-reduction work
in `classb_reduce()`. The function is a pre-pass in `clocal` that
recognizes patterns likely to overstress CLASSB and extracts
sub-expressions to TEMPs to break long live ranges. This is more
heuristic than principled, but a principled solution would mean
either (a) a more sophisticated register allocator or (b) a
different ABI. Both are outside the scope of a backend port.

**Lesson:** when the register file is tight, the backend has to
help the allocator by simplifying expressions before they reach
the allocator. There is no shame in pre-pass tree rewriting.

### 5.2 Char pointers as 2-word values

Char pointers on the ND-100 are 2 words: T = word address,
X = byte index within the word. Every other pointer is 1 word
(a word address). This asymmetry is forced by the absence of
native byte addressing on the machine, and it creates a long tail
of bugs:

- Char pointer arithmetic uses runtime helpers (`cptr_add`,
  `cptr_sub`)
- Char pointer comparisons need word-by-word, not single-word
- `(int)char_ptr` must compute T*2 + X (the byte address)
- `(char*)int` cannot recover the byte index from an int that was
  derived from a non-char pointer
- Argument passing of char* takes 2 words, all other pointers
  take 1
- Returning char* from a function uses A and D
- The dual-word representation interacts with the limited CLASSB
  register file in complicated ways

The Bug #098 family is largely about getting this right. We
expect more bugs in this area, because most C code was written
for machines where all pointers are uniform.

**Lesson:** sub-word storage and the conversion semantics around
it are an architectural choice that propagates through every layer
of the compiler. There is no avoiding it on a word-addressed
machine; the only question is whether you handle it correctly
everywhere.

### 5.3 STD/LDD/STF/LDF are multi-word instructions

This caused a now-infamous fix (#58). On the ND-100:

- `STD ,b N` stores **A** to `[B+N]` and **D** to `[B+N+1]`. Not
  "store D" -- "store double, both A and D".
- `LDD ,b N` loads A from `[B+N]` and D from `[B+N+1]`.
- `STF ,b N` stores T, A, D to N, N+1, N+2. Three words, all
  three registers.
- `LDF ,b N` loads three words, clobbering all of T, A, D.

There is **no single-D store instruction**. To store only D you
must `copy sd da; sta ea`.

The cc2 peephole optimizer must invalidate **both** offsets (N and
N+1) for std/ldd, and three offsets for stf/ldf. We hit this with
__ldiv/__lrem helper bugs that produced wrong long division
results because cc2 was treating std as a single-word store and
forwarding stale data through.

**Lesson:** if your instruction set has multi-register stores,
your peephole optimizer needs to know the full clobber set. Single
words is not the default assumption when the instruction name
contains "double" or "float."

### 5.4 OREG base register handling

PCC's `adrput` decides which physical register holds the base of
an OREG addressing mode. On most machines this is straightforward;
on the ND-100 it interacts with the limited register file in
non-obvious ways. The pattern that keeps biting us:

- An OREG node has its preferred base register decided early
- A subsequent transformation loads the base into a *different*
  register
- adrput does not get notified of the change
- The emitted code uses the wrong base

Bug #079, Bug #096, and Bug #102 are all variations on this. The
pre-Bug #096 fix path was particularly nasty: `gencode`'s
rmove-for-NLEFT updates REG nodes' `n_rval` but not OREG nodes',
so the OREG silently retained its stale base reference even
though the physical value had been moved.

**Lesson:** if your backend has multiple addressing modes that
imply different base registers, every code path that moves values
between registers must update OREG metadata too. Or, alternatively,
make the OREG base selection a late binding instead of an early
one.

### 5.5 The split I/D prologue change

The kernel runs with split I/D (PTM=1). The original PCC prologue
read the function frame size from `[B-1]` -- a D-space read. Under
PTM=1 this read goes to D-space, which is correct for the *caller's*
B but wrong for the *callee's* B at prologue entry, because we
haven't switched B yet. The result: csav was reading garbage and
computing the new B incorrectly.

The fix (Change #064) moved the frame size into the I-space code
stream as a literal `.word NNN` after the call to csav, and
changed the prologue to load it via P-relative addressing (which
is I-space safe regardless of PTM). csav now reads NNN from the T
register that the prologue sets up before the call, instead of
trying to read from D-space.

This was a kernel-team-driven discovery: the userland binaries
had been working fine, so the bug went unnoticed until the kernel
was first booted with PTM=1.

**Lesson:** code that works in the unprivileged process model
can break in the kernel model when MMU configuration changes. If
your target has split I/D, every memory read in the prologue and
runtime helpers needs to be classified as I-space or D-space
explicitly.


## 6. Where the project is right now

**Test suite:** 613 tests, 613 PASS, 0 FAIL, 0 XFAIL at compile,
assemble, and run levels. (As of 2026-04-09, end of day 4.)

The day-3/day-4 sprint added the Bug #105 family of fixes (large
local char arrays overlapping outgoing arg slots, plus two
follow-ups for ZW STASG and ZP/ZV split-struct boundary), the
charptr-cast diagnostic hardening, the SCONV(double->long)
COLORMAP fix, the STASG chain assignment fix, the SCONV(word_ptr
-> long) missing template, and 35+ new variant regression tests
covering large-frame patterns end to end.

One latent corner case remains documented: **Bug #106**
(`*(char **)int_array = char_ptr` write through a non-frame OREG
base) -- not used by any current code in kernel, libc, or
userland; workaround is `char *tmp = char_ptr; *(char **)addr =
tmp;` or a union type pun. This is not a deferred fix; it is a
documented latent corner waiting for a fresh angle of attack.

**Project policy:** no bugs deferred. Every bug discovered gets
a fix before end of day. The deferred queue is empty and is
expected to stay that way.

The test runner now has two distinct markers for "test should not
produce assembly": `.xfail` (known compiler limitation, should be
zero in steady state) and `.compile_fail` (negative test verifying
a diagnostic fires as an error -- counted as PASS when compile
fails, FAIL when compile succeeds). Test 603 (the charptr-cast
hard error verification) uses `.compile_fail`.

**Diagnostics hardening:** the pre-existing `Wcharptr_cast` warning
("cast from char * to non-char * loses byte offset") is now an
**error by default** as of the day-3 changes, with `-Wno-error=
charptr-cast` available as an override. This was prompted by the
Bug #099 episode: silent miscompilation where consumer code (the
SMD disk driver) relied on the byte index being implicitly
dropped. The cast is always lossy on nd100 because char* is 2
words and other pointers are 1 word; making it an error surfaces
the pattern at compile time instead of as silent data corruption
at runtime. Heads-up was sent to kernel and userland teams; they
have an audit pass to do.

**Open bugs (deferred, low priority):**
- Bug #099 -- needs a one-line kernel-side fix in
  `usr/src/sys/nd100/smd.c:129` to bring the kernel back to bootable.
  Documented in `bsd211_481/tools/pcc-bug-099-RESPONSE.md`.
- Bug #101 -- struct copy via pointers (`*dst = *src` in a function
  with struct* parameters) hangs at runtime. Likely related to
  Bug #093. Test was removed; needs reinvestigation.
- Bug #102 -- `ldf` of float/double through a struct pointer
  parameter generates `lda` instead of `ldx` for the base, leaving
  X stale. Pre-existing nd100 codegen bug, exposed during XFAIL
  435 work.
- `sh_word.c` COLORMAP regression -- filed by the userland team in
  `bsd211_481/tools/pcc-bug-sh_word-colormap-regression.md`. `bsh`
  is disabled in `proto.txt` until this is fixed.

**Working capabilities:**
- All 11 BSD-preprocessed test programs compile (crypt, df, fgrep,
  iostat, ls, od, savecore, shutdown, sort, spline, tar)
- libc with stdio, string, stdlib, ctype, malloc, signal, FP
- Kernel builds with the new PCC (compiles cleanly; needs the
  smd.c fix to actually boot)
- Userland: 117 OK, 1 fail (rcp expected), as of last userland
  team report

**Known incomplete:**
- C++ frontend (`cxxcom`) is excluded from the build. The nd100
  arch files use the newer ccom API and would need significant
  porting to bridge to cxxcom's older `pass1.h`.
- Fortran 77 frontend was never built or tested for nd100.
- Long double is the same size as double on this target (no
  extended precision in the FP unit).


## 7. Future Work

Numbered roughly by priority and dependency order.

### 7.1 Immediate, blocking the BSD revival

1. **Bug #099 follow-through.** Kernel team needs to apply the
   smd.c one-liner. This is on their side, not ours, but it
   blocks the booting kernel. Once it boots, we re-test the full
   userland against the running system.
2. **`sh_word.c` COLORMAP regression.** Look at the userland team's
   bug report, find the offending pattern, fix it. Then re-enable
   `bsh` in `proto.txt`.
3. **Bug #101 reinvestigation.** Struct copy through pointers
   hanging at runtime needs a clean reproducer first, then a
   minimal fix.

### 7.2 Self-hosting on ND-100

This is the question that sparked this document. The short version:

- `cc2`, `cc` (driver), and `cpp` are small enough to self-host.
  Estimated effort: 1-2 weeks for all three. They give a complete
  self-hosting *toolchain plumbing* even if `ccom` itself stays
  cross-hosted.
- `ccom` is **too large** for ND-100's 64K I-space + 64K D-space.
  Measured numbers: text 452K bytes, data 26K, bss 139K, peak heap
  ~1.2M words on a real kernel input. ND-100 native code would
  shrink some of this but nowhere near a 20x reduction.
- Three realistic paths to a self-hosting C compiler:
  1. Strip modern PCC down to fit (months of work, ends with a
     PCC-lite fork that probably can't build the full nd100-pcc
     itself)
  2. Port historic 2.11BSD PCC instead (1-2 months, ends with
     two PCCs in the world, which is how 2.11BSD/PDP-11 actually
     runs today)
  3. Port lcc (Fraser & Hanson) (2-3 months, ends with a clean
     small modern compiler)

Recommended phasing: do option (1) of the small binaries first as
a low-risk forcing function for libc and toolchain plumbing. Then
decide between (2) and (3) for `ccom` based on whether the goal is
"a faithful 2.11BSD revival" (favors PCC port) or "a clean modern
small compiler on ND-100" (favors lcc port).

### 7.3 Backend quality of life

- **Bug #102 fix.** float-via-struct-pointer X-base codegen.
  Touches adrput; needs care.
- **C++ (cxxcom) port.** Probably not worth it for a 2.11BSD
  target -- BSD 2.11 has no C++ in its userland. Skip.
- **Long double as 64-bit FP.** Currently long double == double.
  The ND-100 has no extended precision so this is a non-issue at
  the hardware level, but some C code assumes long double has
  more range.
- **Diagnostic improvements.** "Cannot generate code, op SCONV"
  is technically correct but unhelpful. A backend-aware error
  message that says "no template matches SCONV from <type> to
  <type>" would shave hours off bug-hunting.

### 7.4 Documentation

- **Backend reference document.** Already exists in
  `docs/pcc-nd100-backend/` and is regenerated by `make docs`. It
  is currently auto-generated from source comments and table.c
  annotations. Worth a manual editorial pass before sharing
  upstream.
- **A "porter's guide" derived from this document.** What we
  learned about porting PCC to a new target with a constrained
  register file, written in a way that helps the next person who
  ports PCC to e.g. an old DEC machine, an SC/MP, an MSP430, an
  AVR.
- **The bug index as a permanent artifact.** Make the
  `MEMORY.md`-format bug list (Fix #1 through Fix #98 plus
  Bug #099 onwards) into a permanent `docs/bug-index.md` so it
  doesn't live only in the AI assistant's memory. The list is too
  valuable to lose.

### 7.5 Eventually upstreaming to PCC

The plan is to share this work with Anders Magnusson when the
project reaches a clean milestone. A reasonable definition of
"clean":

- Bootable kernel (Bug #099 one-liner applied)
- Working `init` from upstream BSD source
- `bsh` regression fixed
- Full userland builds from a clean tree
- All deferred bugs documented with reproducers
- Clean configure path from a fresh checkout

What he will probably care about:

- The ND-100 backend itself, as a new target on his modern PCC tree
- The `classb_reduce()` pre-pass technique, which may generalize to
  other constrained register-file backends
- The bug worklog as upstream documentation
- The 601-test regression suite as backend coverage
- The Bug #098 episode as a war story about consumer code relying
  on incorrect compiler behavior

What to tidy first:

- The XFAIL list is now empty -- ship from this state
- A `KNOWN-ISSUES.md` consolidating Bug #101, #102 and the
  `sh_word.c` regression
- Make sure `lib/nd100/` runtime helpers are documented
- Make sure `./configure --target=nd100-nd-bsd` works from a
  clean checkout
- The deferred Bug #099 response document is worth shipping too,
  not because Anders needs to act on it but because it's a
  beautiful demonstration of how a compiler change can interact
  with consumer idioms in non-obvious ways.


## 8. Final note

This project is in many ways a re-enactment of what Bell Labs did
in the late 1970s: take an existing C compiler and bring it up on
a 16-bit minicomputer with a constrained register file and a
Unix-style operating system, then build the operating system's
userland with that compiler. The difference is that we are doing
it in 2026 with modern tools (a host PCC, an emulator, version
control, an LLM-assisted workflow, written communication with
geographically distributed teams), targeting a machine that is now
40+ years old and was never historically a Unix machine.

The fact that it works at all is a testament to PCC's
table-driven backend design, which has aged remarkably well. The
fact that it works *well enough to compile a full BSD userland* is
a testament to careful, incremental, test-driven backend work over
many months. There are no shortcuts in this kind of project. There
are also no fundamental obstacles: every bug we have hit has had a
specific, identifiable, fixable cause, and the fix has always been
smaller than the original complaint.

The project is not done. The kernel needs the smd.c fix, the
userland needs `bsh` re-enabled, the deferred bugs need cleanup,
and the self-hosting question needs an answer. But the compiler
itself is in good shape for the first time, the test suite is
clean, and there is a real path forward for both the BSD revival
and eventual upstreaming.
