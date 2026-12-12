# ND-100 Large Frame Support

## The Problem

The ND-100 instruction word encodes memory addressing with an 8-bit signed
displacement field (range: -128 to +127).  Local variables are accessed
relative to the B register (frame pointer) using `,b N` addressing.

With `stkcallpos = -(NNN+1)`, NNN=127 gives displacement -128, the
absolute minimum 8-bit signed value.  Displacements beyond -128 cannot
be encoded in a single instruction.  Functions with more than ~119 words
of user locals (after accounting for reserved slots and argument scratch)
have variables in the "far zone" that require multi-instruction access.

Common BSD functions that exceed this limit:
- `namei()`: `char path[MAXPATHLEN]` = 128 words alone
- `fstab.c`: `char subline[256]` = 128 words + locals
- `getwd.c`: `char pathname[256]` + `char buf[256]` + locals
- `ctime.c`: multiple arrays + struct tm

## Solution: Indirect B-Relative Addressing

Large frames stay **entirely on the stack** (re-entrant by construction).
Variables in the far zone are accessed via **indirect B-relative**
addressing (`op i ,b -3`), which reads a pointer from the near-zone
scratch slot B[-3] and accesses the target through it.

### Frame Layout

```
                Offset from B
    +-----------+---------+-------------------------------------
    | argN      | B + N+1 |  Additional arguments
    | arg0      | B + 2   |  First argument
    | saved ret | B + 1   |  Return address
    | saved B   | B + 0   |  Previous frame pointer
    +-----------+---------+-------------------------------------
    | NNN       | B - 1   |  Frame size (16-bit, stored by csav)
    | (pad)     | B - 2   |  Padding (absorbs STD ,b -3 D spill)
    | far_ptr   | B - 3   |  Far-access scratch pointer
    | far_addr  | B - 4   |  Far-access scratch (address save)
    | far_save  | B - 5   |  Far-access scratch (value save)
    | _ovno     | B - 6   |  Saved overlay number (kernel only)
    +-----------+---------+----- AUTOINIT boundary (6 words) ----
    | local 0   | B - 7   |  First user local variable        |
    | local 1   | B - 8   |                                    | NEAR
    | ...       |         |                                    | ZONE
    | local K   | B - K-6 |  (K = spill_near_limit - 6)       |
    +-----------+---------+----- spill_near_limit boundary -----
    | local K+1 | B-K-7   |  First far-zone local             | FAR
    | ...       |         |  (accessed via indirect B[-3])     | ZONE
    | local M   | B - M-6 |  Last local                        |
    +-----------+---------+-------------------------------------
    | scratch   |         |  Outgoing call argument area
    | arg area  | B-(NNN+1) = stkcallpos
    +-----------+---------+-------------------------------------
```

- **Near zone**: B[-7] through B[-(spill_near_limit+6)].
  Accessed directly via `,b N` (single instruction).
- **Far zone**: B[-(spill_near_limit+7)] through B[-NNN].
  Accessed via indirect B[-3] (multi-instruction preamble).
- **spill_near_limit** = 127 - max(maxargsz, 8).
  Typical value: 119 (when maxargsz <= 8).

### How Far Access Works

The B[-3] scratch slot is used as an indirect pointer.  Before each far
access, the compiler emits a preamble that computes the target address
and stores it in B[-3], then uses indirect B-relative to access through it.

#### Far Load into A (lda)

```asm
    ; A is being loaded, so clobbering it is fine
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset (target address)
    sta ,b -3               ; B[-3] = target address
    lda i ,b -3             ; A = MEM[target address]
```

#### Far Load into T or X (ldt, ldx)

```asm
    ; A might hold a live value -- save it first
    sta ,b -4               ; B[-4] = A (save)
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -3               ; B[-3] = target address
    lda ,b -4               ; A restored
    ldt i ,b -3             ; T = MEM[target address]
```

#### Far Store from A (sta)

```asm
    ; The template already printed "sta" before adrput is called.
    ; The first instruction completes as "sta ,b -3" (saves value!)
    sta ,b -3               ; B[-3] = A (save value to store)
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -4               ; B[-4] = target address
    lda ,b -3               ; A = value (restore)
    sta i ,b -4             ; MEM[target address] = A
```

#### Far Store from T or X (stt, stx)

```asm
    stt ,b -3               ; B[-3] = T (save value)
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -4               ; B[-4] = target address
    ldt ,b -3               ; T = value (restore)
    stt i ,b -4             ; MEM[target address] = T
```

#### Far Double-Word Store (std -- stores both A and D)

```asm
    std ,b -3               ; B[-3] = A, B[-2] = D (save both; B[-2] is padding)
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -5               ; B[-5] = target address
    ldd ,b -3               ; A, D restored
    std i ,b -5             ; MEM[target] = A, MEM[target+1] = D
```

#### Far Double-Word Load (ldd)

```asm
    ; Both A and D are being loaded, preamble clobber is fine
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -3               ; B[-3] = target address
    ldd i ,b -3             ; A = MEM[target], D = MEM[target+1]
```

#### Far Store Zero (stz)

```asm
    stz ,b -3               ; B[-3] = 0 (harmless)
    copy sb da              ; A = B
    add [.word offset]      ; A = B + offset
    sta ,b -4               ; B[-4] = target address
    stz i ,b -4             ; MEM[target address] = 0
```

### Literal Fences (Split I/D Safety)

Each `add [.word offset]` in the preamble creates a literal pool entry.
In large functions (e.g., `namei()` with 289 far accesses), these literals
can drift beyond the 128-word P-relative displacement range.  When the
assembler switches to absolute mode (mode 2), the `ADD` instruction
reads from **D-space** instead of **I-space** under PTM=1 (split I/D),
returning garbage.

**Fix**: `emit_add_imm()` emits a **literal fence** (`jmp L; L:`) after
each `add [.word]`.  This forces the assembler to dump the literal pool
immediately, guaranteeing the literal stays within P-relative range and
is always fetched from I-space.

```asm
    ; Far load with literal fence (actual generated code):
    copy sb da
    add [.word 0177576]      ; literal pool entry for -130
    jmp L999                 ; literal fence: forces pool dump
L999:
    sta ,b -3
    lda i ,b -3
```

The fence is a no-op at runtime (jump to next instruction) but prevents
the critical literal-drift bug that caused the kernel to read dp->i_size
as 131072 instead of 1024 in namei().

### Re-Entrancy

The frame is entirely on the stack.  Each function invocation gets its own
copy of all locals (near AND far).  If a kernel function sleeps and another
process enters the same function, both have separate stack frames with
separate far-zone variables.  No shared static state.

This is the key improvement over the old static `_ovf` mechanism, which
used a single `.comm` BSS block shared across all invocations.

### Performance

| Access type | Near zone | Far zone |
|-------------|-----------|----------|
| Load to A (lda) | 1 instruction | 6 instructions (incl. fence) |
| Load to T/X (ldt/ldx) | 1 instruction | 8 instructions (incl. fence + A save) |
| Store from A (sta) | 1 instruction | 8 instructions (incl. fence) |
| Store from T/X (stt/stx) | 1 instruction | 8 instructions (incl. fence) |
| Double load (ldd) | 1 instruction | 6 instructions (incl. fence) |
| Double store (std) | 1 instruction | 8 instructions (incl. fence) |
| Store zero (stz) | 1 instruction | 8 instructions (incl. fence) |

Code size increases ~25% for functions with NNN > 127 due to fence
instructions.  Functions with NNN <= 127 have zero far-zone accesses
and no overhead.

In practice, hot-path variables should be declared before large arrays so
they land in the near zone.

### Interaction with csav/cret

The csav prologue reads NNN from the T register (16-bit, no limit).  It
computes callee_B = old_B - (caller_NNN + 3).  This works correctly for
any NNN value up to 32767.

The `NNN` stored at B[-1] is the **true** frame size (not clamped).  The
callee's csav uses caller_NNN to place its frame below the caller's
full frame, ensuring no overlap.

### Spill Detection

Spill mode is detected in two places:

1. **Early detection** (`myreader()` in `arch/nd100/local2.c`):
   Before register allocation, estimates if NNN > 127 based on initial
   auto offset and temp count.  Sets `spill_active` and `spill_near_limit`
   so `notoff()` can accept far B-relative OREGs during regalloc.

2. **Prologue** (`prologue()` in `arch/nd100/local2.c`):
   Final computation of actual_NNN.  If > 127, confirms spill state.
   Emits the true NNN in the prologue (no clamping).

### Constants

From `arch/nd100/macdefs.h`:
```c
#define AUTOINIT  96    /* 6 words: B-1 NNN, B-2 pad, B-3..B-5 scratch, B-6 _ovno */
#define MIN_NNN   62    /* minimum frame for runtime helpers */
```

`spill_near_limit = 127 - max(maxargsz, 8)` (typically 119).

### Test Coverage

- Test 275 (`275_frame_limit_128`): 128-word frame with char[252] + locals.
- Test 276 (`276_frame_limit_143`): 143-word frame with char[256] + loops.
- Test 713 (`713_large_frame_reentrant`): char path[256] + int locals.
  Verifies far-zone read/write on emulator.
- Test 714 (`714_far_struct_field`): struct field access through pointer
  with large frame.  Reproduces the kernel dp->i_size regression pattern
  (namei-like: many locals, function calls, long field read).
- Tests 609, 610: far-zone variants with structs, longs, charptrs.
- Tests 636-668: various spill patterns (boundary, struct copy, etc.)
- Tests 701-710: spill mechanism edge cases.

All 709 tests pass at compile, assemble, and run levels.

---

## Historical Note: Static _ovf Mechanism (Removed)

Prior to this fix, functions with NNN > 127 used a static `.comm` BSS
area (`_ovf`) for far-zone locals.  Access used absolute indirect
addressing (`op i [.word _ovf+N]`) which was a single instruction but
NOT re-entrant.  This was removed in commit 0d538ab (2026-05-16) in
favor of the indirect B-relative approach described above.

The APT-based approach previously documented as a "future enhancement"
is no longer needed since the current solution is fully re-entrant
without hardware page table support.
