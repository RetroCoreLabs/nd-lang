# ND-100 Calling Convention and Stack Frame

Current as of 2026-09-18. Sources: `lib/nd100/csav.s`, `lib/nd100/cret.s`,
`lib/nd100/crt0.s`, `arch/nd100/local2.c` (`prologue()`, lines 104-116 and
224-320), `arch/nd100/macdefs.h` (`AUTOINIT`, `ARGINIT`), and the generated
`pcc-nd100-backend/12-spill.md`. The February 2026 design discussion that
preceded this convention, including the rejected hardware ENTR/LEAVE model and
the L-register idea, is kept unchanged in
`old/nd100-stack-frames.md`. Large
frames (NNN > 127) are described in `old/nd100-large-frames.md`.

## 1. Registers involved

| Register | Role in the convention |
|----------|------------------------|
| B | Frame pointer. There is no separate stack pointer; every frame is placed relative to the caller's frame by `csav`. |
| L | Link register written by `JPL`; read by `EXIT`. Only live between a call and `csav`, and between `cret` and the return. |
| T | Carries the callee's frame size NNN into `csav` (loaded P-relative in the prologue, so it is read from instruction space under split I/D). |
| A | Return address on entry to `csav`; integer or word-pointer return value on exit from `cret`. |
| A:D | `long` and `char *` return values (A = MSW or word address, D = LSW or byte index). |
| T:A:D | Floating-point return value; such functions return through `fcret`, which preserves all three. |

All of A, D, T, X are caller-saved. Nothing is preserved across a call except
B and the memory frame.

## 2. Prologue emitted by the compiler

`arch/nd100/local2.c` `prologue()` emits, for every function:

```
_func:
	ldt [.word NNN ]
	copy sl da
	jpl i [.word csav ]
	.word NNN
	jmp Lbody
Lbody:
```

| Step | Instruction | Effect |
|------|-------------|--------|
| 1 | `ldt [.word NNN]` | T = frame size in words. P-relative load, instruction space. |
| 2 | `copy sl da` | A = return address left in L by the caller's `JPL`. |
| 3 | `jpl i [.word csav]` | Jump to `csav`; L now points at the inline `.word NNN`. |
| 4 | `.word NNN` | Kept for compatibility; `csav` no longer reads it, it skips over it. |
| 5 | `jmp Lbody` | Literal fence: forces the assembler to place the `[.word]` literals here. |

NNN is computed as `p2maxautooff + max(maxargsz, 8)`: the reserved header,
the locals and temporaries, plus at least eight words below the last local
for outgoing arguments and helper scratch. The minimum is 14 words for a
function with no locals. There is no upper clamp (`local2.c:104-116`).

## 3. What `csav` does

`lib/nd100/csav.s`, on entry: T = callee NNN, A = return address, L = address
of the `.word NNN`, B = caller's frame.

| Step | Code | Effect |
|------|------|--------|
| 1 | `copy sa dd` | D = return address |
| 2 | `lda ,b -1` | A = caller's NNN (stored in the caller's own frame at B-1) |
| 3 | `rinc da` x3 | A = caller_NNN + 3 |
| 4 | `copy sb dx; rsub sa dx` | X = old_B - (caller_NNN + 3) = new B |
| 5 | `copy sb da; sta ,x 0` | new_B[0] = old B |
| 6 | `copy sd da; sta ,x 1` | new_B[1] = return address |
| 7 | `copy st da; sta ,x -1` | new_B[-1] = callee NNN |
| 8 | `copy sx db` | B = new B |
| 9 | `copy sl da; rinc da; copy sa dl; exit` | resume after the `.word NNN` |

The placement rule `new_B = old_B - caller_NNN - 3` puts the callee's B+2
exactly where the caller stored its first outgoing argument
(`stkcallpos = -(caller_NNN + 1)`), so arguments are never copied.

`crt0.s` builds the first frame by hand: B = 0xFE00 (below the shadow memory
at 0xFF00), zeroes B-2 and B-1, subtracts 2, stores NNN = 0 at B-1, and calls
`_main`; `halt` on return.

## 4. Frame layout after `csav`

| Offset | Content | Notes |
|--------|---------|-------|
| B+N+1 | argN | rightmost argument |
| B+3 | arg1 | |
| B+2 | arg0 | first argument (`ARGINIT` = 32 bits = 2 words); a `char *` argument takes two words, T then X |
| B+1 | saved L | return address |
| B+0 | saved B | caller's frame pointer |
| B-1 | NNN | this function's frame size |
| B-2 | pad | absorbs the D word of `std ,b -3` so it cannot overwrite `_ovno` |
| B-3 | far_ptr | far-access scratch: computed address (large frames) |
| B-4 | far_addr | far-access scratch |
| B-5 | far_save | far-access scratch |
| B-6 | `_ovno` | overlay number saved by the kernel's own `csav` |
| B-7 | local 0 | first user local (`AUTOINIT` = 96 bits = 6 words reserved) |
| ... | locals, temporaries | direct `,b N` addressing while N >= -128 |
| B-(NNN+1) .. B-(NNN+8) | helper scratch / outgoing args | `stkcallpos`; `__ldiv`, `__lmul`, `dtofix`, `cptr_norm` and FP staging use these eight words |

Six words of header below B plus two above: the layout history (`AUTOINIT`
0, 16, 32, 80, 96) is in `pcc-nd100-timeline.md` section 8.

## 5. Calls and returns

Caller side, for `f(3, 4)` (`tests/nd100/10_add.expected`):

```
	saa 04
	sta ,b -16		# arg1 at stkcallpos+1
	saa 03
	sta ,b -17		# arg0 at stkcallpos
	jpl i [.word _add]
	sta ,b -7		# result from A
```

Callee side reads `lda ,b 2` and `ldt ,b 3`. Struct arguments are copied
into the argument area word by word (Fix 28); struct results are returned
through a hidden first argument that points at a caller-allocated buffer
(Fix 40).

Epilogue (`local2.c` `eoftn()`): the return value is left in A (or A:D, or
T:A:D) and the function ends with `jmp i [.word cret ]`, or
`jmp i [.word fcret ]` for floating-point results.

`cret` (`lib/nd100/cret.s`): saves A in T, loads L from B+1 and B from B+0,
restores A, `exit`. `fcret` does the same using X as scratch so that T, A and
D survive.

## 6. Why not the hardware ENTR/LEAVE frames

The ND-100 `ENTR` instruction builds a frame with 128 words of system
bookkeeping below B (LINK, PREVB, STP, SMAX, error code) and places locals at
positive offsets. For C functions that need a few words this is wasteful and
awkward, and it was designed for SINTRAN III and Nord-PL. The software chain
above costs eight words per frame and about ten instructions in `csav`. The
comparison table and the reasoning are in
`old/nd100-stack-frames.md` section 2.

## 7. Split instruction/data space

Under the 0411 memory configuration with PTM=1, X-relative and absolute
loads read data space while P-relative loads read instruction space. The
prologue therefore loads NNN with `ldt [.word NNN]` (P-relative) rather than
letting `csav` read the inline word through L (Change #064, commit
`f0e9964`). Far-access preambles carry a literal fence for the same reason
(`old/nd100-large-frames.md`, "Literal Fences").
