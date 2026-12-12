# Update BSD Kernel Assembly for Variable NNN Frame Convention

## What Changed in PCC (Fix #75)

The ND100 PCC compiler no longer uses a fixed 126-word frame size. Each function now gets a frame sized to its actual needs (locals + outgoing args), with a minimum of 62 words (runtime helpers use B-43 through B-62 as scratch).

### Old Convention (FIXED_NNN = 126)

```
csav formula:  callee_B = old_B - NNN - 2     (NNN always 126)
stkcallpos:    -126  (fixed)
locals start:  B-1
.word after jpl: 0176 (always)
leaf arg0:     B-0176  (= B - 126, fixed)
```

### New Convention (variable NNN, stored at B-1)

```
csav formula:  callee_B = old_B - caller_NNN - 3
stkcallpos:    -(NNN + 1)  (per function)
locals start:  B-2  (B-1 is reserved for frame size)
.word after jpl: varies per function (min 076, max 0177)
leaf arg0:     B - (caller_NNN + 1)  (varies!)
```

Key difference: **B-1 is now reserved** to store the function's own NNN value. csav reads the CALLER's `[B-1]` to know how far down to place the callee's frame. This is what makes variable frame sizes work -- the caller's NNN tells csav where the caller's outgoing arg area ends.

### Frame Layout Comparison

```
OLD:                          NEW:
B+N: argN                     B+N: argN
B+2: arg0                     B+2: arg0
B+1: saved return addr        B+1: saved return addr
B+0: saved old B              B+0: saved old B
B-1: local 0                  B-1: callee NNN  <-- NEW
B-2: local 1                  B-2: local 0
B-3: local 2                  B-3: local 1
...                           ...
B-126: outgoing arg area      B-(NNN+1): outgoing arg area
```

### Why This Matters

Functions with large local arrays (e.g. `char buf[200]` = 100 words) previously overlapped with the callee's frame because NNN was always 126 regardless of actual usage. With variable NNN, a function with 100 words of locals gets NNN=100 (or 102 with args), and csav places the callee frame correctly below all locals.

### Backward Compatibility: NONE

Old and new conventions are **fundamentally incompatible**. Old code does not store NNN at B-1, so new csav reads garbage from that location. ALL assembly code must be updated atomically. There is no mixed-mode path.

---

## Files to Update

### 1. Kernel csav (REWRITE)

**File:** `usr/src/sys/nd100/mch_csv.s` -- csav routine (lines 43-61)

Replace the entire csav routine with the new version. cret is UNCHANGED (it only uses B+0 and B+1).

**Old csav:**
```asm
csav:
	copy sa dd		# D = return address (save A)
	copy sl dx		# X = L (address of .word NNN)
	lda ,x 0		# A = MEM[L] = NNN (frame size)
	rinc da			# A = NNN + 1
	rinc da			# A = NNN + 2
	copy sa dt		# T = NNN + 2
	copy sb da		# A = old B
	rsub st da		# A = old_B - (NNN + 2) = new_B
	copy sa dx		# X = new_B
	copy sb da		# A = old B (for saving)
	sta ,x 0		# MEM[new_B + 0] = old B
	copy sd da		# A = return address
	sta ,x 1		# MEM[new_B + 1] = return address
	copy sx db		# B = new_B (set new frame pointer)
	copy sl da		# A = L
	rinc da			# A = L + 1
	copy sa dl		# L = L + 1
	exit			# jump to first instruction after .word
```

**New csav:**
```asm
csav:
	copy sa dd	# D = return address (save A)
	copy sl dx	# X = addr of .word callee_NNN
	lda ,x 0	# A = callee_NNN (from .word)
	copy sa dt	# T = callee_NNN (save for later)
	lda ,b -1	# A = caller_NNN (from caller's B-1)
	rinc da		# A = caller_NNN + 1
	rinc da		# A = caller_NNN + 2
	rinc da		# A = caller_NNN + 3
	copy sb dx	# X = old_B
	rsub sa dx	# X = old_B - (caller_NNN + 3) = callee_B
	copy sb da	# A = old_B
	sta ,x 0	# callee_B[0] = old_B (save frame pointer)
	copy sd da	# A = return address
	sta ,x 1	# callee_B[1] = return address
	copy st da	# A = callee_NNN
	sta ,x -1	# callee_B[-1] = callee_NNN (frame size)
	copy sx db	# B = callee_B (set new frame pointer)
	copy sl da	# A = L
	rinc da		# A = L + 1
	copy sa dl	# L = L + 1
	exit		# PC = L (continue after .word)
```

**Key changes:**
- Reads caller_NNN from `[B-1]` (old code ignored this)
- Uses `caller_NNN + 3` instead of `callee_NNN + 2` for frame placement
- Stores callee_NNN at `callee_B[-1]` after setting up the frame
- cret is UNCHANGED -- leave it as-is

### 2. Kernel mch_start.s (ADD `stz ,b -1` after each frame setup)

**File:** `usr/src/sys/nd100/mch_start.s`

There are TWO frame setups in this file. Both need `stz ,b -1` added AFTER the `aab -2` instruction.

**Location 1 (lines 97-99) -- boot stack frame:**
```asm
	# BEFORE:
	stz ,b -2		# MEM[B-2] = 0 (no previous frame)
	stz ,b -1		# MEM[B-1] = 0 (return addr placeholder)
	aab -2			# B = B - 2 (initial frame pointer)

	# AFTER:
	stz ,b -2		# MEM[B-2] = 0 (no previous frame)
	stz ,b -1		# MEM[B-1] = 0 (return addr placeholder)
	aab -2			# B = B - 2 (initial frame pointer)
	stz ,b -1		# MEM[B-1] = 0 (NNN=0 for startup frame)
```

**Location 2 (lines 118-120) -- u-area stack frame:**
```asm
	# BEFORE:
	stz ,b -2		# [0xF3FE] = 0 (no previous frame)
	stz ,b -1		# [0xF3FF] = 0 (return placeholder)
	aab -2			# B = 0xF3FE (initial frame pointer)

	# AFTER:
	stz ,b -2		# [0xF3FE] = 0 (no previous frame)
	stz ,b -1		# [0xF3FF] = 0 (return placeholder)
	aab -2			# B = 0xF3FE (initial frame pointer)
	stz ,b -1		# MEM[B-1] = 0 (NNN=0 for startup frame)
```

The `stz ,b -1` after `aab -2` stores NNN=0 at B-1 of the initial frame. This tells csav that the startup "function" has zero locals, so the first real function's frame starts at `old_B - 0 - 3 = old_B - 3` (correct: B+0=old_B, B+1=retaddr, then locals start at B-2).

### 3. User crt0.s (ADD `stz ,b -1` + FIX leaf arg offsets)

**File:** `usr/src/lib/libc/nd100/csu/crt0.s`

Two changes needed:

**Change A: Add NNN=0 store after frame setup (after line 41):**
```asm
	# BEFORE:
	stz ,b -2		# no previous frame pointer
	stz ,b -1		# no return address
	aab -2			# B -= 2 (initial frame)

	# AFTER:
	stz ,b -2		# no previous frame pointer
	stz ,b -1		# no return address
	aab -2			# B -= 2 (initial frame)
	stz ,b -1		# NNN=0 for startup frame
```

**Change B: Fix outgoing arg offsets for main() call.**

crt0 is a leaf (no csav), but it calls main() which DOES use csav. csav will read `[B-1]` to get caller's NNN. Since we stored NNN=0 at B-1, csav computes: `callee_B = B - 0 - 3 = B - 3`. So main()'s args must be at `B - (0+1) = B - 1`.

Wait -- that is the NNN slot itself. This is the special case: when NNN=0, stkcallpos = -(0+1) = -1, so args go at B-1 downward. But B-1 holds NNN=0. The first arg overwrites NNN, which is fine because crt0 never calls another function after main returns (it halts or calls _exit).

Actually, let me reconsider. The compiler places outgoing args at `stkcallpos = -(NNN + 1)`. For NNN=0, that is B-1. But for crt0 the NNN=0 is just the bootstrap value -- it does not actually have locals to protect. The caller stores args at B-(NNN+1) = B-1 downward. main()'s csav reads [B-1] = arg0 (not NNN), which is wrong.

**The correct fix for crt0:** Store a proper NNN that accounts for the outgoing args. Since crt0 passes 3 args to main (argc, argv, envp), and has no locals, minimum NNN = 62 (MIN_NNN). Store NNN=62:

```asm
	# AFTER (corrected):
	stz ,b -2		# no previous frame pointer
	stz ,b -1		# no return address
	aab -2			# B -= 2 (initial frame)
	saa 076			# A = 62 (MIN_NNN)
	sta ,b -1		# NNN=62 for startup frame
	# Place args for main(argc, argv, envp) at B-(62+1) = B-63 = B-077
	saa 0
	sta ,b -077		# arg 0 = argc = 0
	saa 0
	sta ,b -076		# arg 1 = argv = NULL
	saa 0
	sta ,b -075		# arg 2 = envp = NULL
```

Note: the old offsets were `B-076, B-075, B-074`. The new offsets with NNN=62 are `B-077, B-076, B-075`. The shift is because stkcallpos changed from -126 (old `B-0176`) to -(62+1) = -63 (`B-077`).

### 4. Syscall Stubs (REWRITE for dynamic arg access)

**File:** `usr/src/sys/nd100/user/syscalls.s`

This is the hardest change. All syscall stubs are **leaf functions** (no csav/cret). In the old convention, args were at fixed `B-0176` (`B - 126`). In the new convention, the caller's stkcallpos varies per caller, so args are at `B - (caller_NNN + 1)` which is unknown to the leaf.

**Solution:** Each leaf stub must read `[B-1]` (the caller's NNN) and compute the arg base dynamically.

**Arg access prolog for leaf functions (7 instructions):**
```asm
	# Compute arg base: X = B - (NNN + 1)
	lda ,b -1		# A = caller's NNN
	rinc da			# A = NNN + 1
	copy sa dt		# T = NNN + 1
	copy sb da		# A = B
	rsub st da		# A = B - (NNN + 1) = arg base
	copy sa dx		# X = arg base
	# Now: arg0 = [X+0], arg1 = [X+1], arg2 = [X+2], etc.
```

**Updated syscall stubs (all of them):**

```asm
# === __exit(status) ===
__exit:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = status
	mon 1
	halt

# === __fork() ===
# No args, no change needed
__fork:
	mon 2
	exit

# === __write(fd, buf, nbytes) ===
# Args: fd(1w), buf_T(1w), buf_X(1w), nbytes(1w)
# char* buf is 2 words: T at arg1, X at arg2
__write:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx		# X = arg base
	# Need: A=fd, D=buf_waddr, X=nbytes
	# But X is our arg base pointer, so load in reverse
	lda ,x 3		# A = nbytes (arg3, past fd+char*)
	copy sa dt		# T = nbytes (save)
	lda ,x 1		# A = buf word address (arg1)
	copy sa dd		# D = buf word address
	lda ,x 0		# A = fd (arg0)
	copy st dx		# X = nbytes
	mon 4
	exit

# === __putc(ch) ===
__putc:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = character
	mon 0100
	exit

# === __wait() ===
# No args, no change needed
__wait:
	mon 7
	exit

# === __open(path, flags) ===
# Args: path_T(1w), path_X(1w), flags(1w)
# char* path is 2 words
__open:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx		# X = arg base
	lda ,x 2		# A = flags (arg2, past char* path)
	copy sa dd		# D = flags
	lda ,x 0		# A = path word address (arg0)
	mon 5
	exit

# === __read(fd, buf, nwords) ===
# Args: fd(1w), buf_waddr(1w), nwords(1w)
__read:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx		# X = arg base
	lda ,x 2		# A = nwords (arg2)
	copy sa dt		# T = nwords (save)
	lda ,x 1		# A = buf word address (arg1)
	copy sa dd		# D = buf word address
	lda ,x 0		# A = fd (arg0)
	copy st dx		# X = nwords
	mon 3
	exit

# === __close(fd) ===
__close:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = fd
	mon 6
	exit

# === __exec(path) ===
__exec:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = path word address
	mon 11
	exit

# === __sync() ===
# No args, no change needed
__sync:
	mon 36
	exit

# === __sbrk(incr) ===
__sbrk:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = increment
	mon 17
	exit

# === __dup(fd) ===
__dup:
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx
	lda ,x 0		# A = fd
	mon 41
	exit
```

### 5. setjmp / _setjmp (REWRITE for dynamic arg access)

**Files:**
- `usr/src/lib/libc/nd100/gen/setjmp.s`
- `usr/src/lib/libc/nd100/gen/_setjmp.s`

Both are leaf functions. Same pattern: replace hardcoded `B-076`/`B-075` with dynamic arg base.

**setjmp.s updated:**
```asm
_setjmp:
	# Compute arg base
	lda ,b -1		# A = caller's NNN
	rinc da			# A = NNN + 1
	copy sa dt		# T = NNN + 1
	copy sb da		# A = B
	rsub st da		# A = B - (NNN + 1)
	copy sa dx		# X = arg base
	# arg0 = env pointer
	lda ,x 0		# A = env
	copy sa dx		# X = env
	copy sb da		# A = B
	sta ,x 0		# env[0] = B
	copy sb da		# A = B
	sta ,x 1		# env[1] = B
	copy sl da		# A = L
	sta ,x 2		# env[2] = return address
	saa 0			# return 0
	exit

_longjmp:
	# Compute arg base
	lda ,b -1
	rinc da
	copy sa dt
	copy sb da
	rsub st da
	copy sa dx		# X = arg base
	# arg0 = env, arg1 = val
	lda ,x 1		# A = val (arg1)
	copy sa dt		# T = val (save)
	lda ,x 0		# A = env (arg0)
	copy sa dx		# X = env
	# If val == 0, make it 1
	copy st da		# A = val
	jaz longjmp_one
	jmp longjmp_go
longjmp_one:
	saa 1
	copy sa dt
longjmp_go:
	lda ,x 0		# A = saved B
	copy sa db		# B = saved frame pointer
	lda ,x 2		# A = saved return address
	copy sa dl		# L = return address
	copy st da		# A = val
	exit
```

Apply same pattern to `_setjmp.s` (identical logic, different label names).

### 6. doprnt.s (TWO changes)

**File:** `usr/src/lib/libc/nd100/stdio/doprnt.s`

**Change A: Local variable offsets shift by 1** (B-1 is now NNN, not local 0).

All local offsets in non-leaf functions compiled with the new convention shift by -1. Since doprnt is hand-written assembly, update ALL B-negative offsets:

| Old | New | Purpose |
|-----|-----|---------|
| B-1 | B-2 | fd |
| B-2 | B-3 | bufpos |
| B-3 | B-4 | scratch / string T |
| B-4 | B-5 | scratch / string X |
| B-5 | B-6 | iop->_flag |
| B-6 | B-7 | value high / 16-bit value |
| B-7 | B-8 | value low / digit count |
| B-8 | B-9 | digit count / remaining |
| B-9..B-30 | B-10..B-31 | digit buffer |
| B-27..B-30 | B-28..B-31 | long div temporaries |
| B-31 | B-32 | dp_oc_str scratch T |
| B-32 | B-33 | dp_oc_str scratch X |
| B-55 | B-56 | dp_outch saved L |
| B-56 | B-57 | dp_flush saved L |

**Change B: The `.word 076` frame size stays the same** (062 octal = 50 decimal was adequate before, 076 = 62 decimal is the new minimum). The frame size 076 (62 decimal) happens to be exactly MIN_NNN, so it still works. However, verify the highest local offset used: B-57 (new) = 57 words. Since NNN=62 and locals go from B-2 to B-(NNN), the range is B-2 to B-62 = 61 locals. B-57 is within this range. Good.

**Change C: dp_flush _write arg placement.**

dp_flush places args for the leaf _write syscall. The old code used:
```asm
	sta ,b -62		# arg1: fd      (= B - 076)
	sta ,b -61		# arg2: buf     (= B - 075)
	sta ,b -60		# arg3: count   (= B - 074)
```

With the new convention, _write reads args dynamically from `B - (caller_NNN + 1)`. doprnt has NNN=62 (076 octal), so stkcallpos = -(62 + 1) = -63. Outgoing args start at B-63:
```asm
	sta ,b -63		# arg1: fd      (= B - 077)
	sta ,b -62		# arg2: buf     (= B - 076)
	sta ,b -61		# arg3: count   (= B - 075)
```

Wait -- this conflicts. _write is a leaf that computes its arg base from `[B-1]` of its CALLER. _write's caller is doprnt. _write reads `[doprnt's B - 1]` = doprnt's NNN = 62. Then: `arg_base = B - (62 + 1) = B - 63`. So doprnt must place args at B-63 (arg0), B-62 (arg1), B-61 (arg2). Updated:
```asm
	lda ,b -2		# A = fd (was B-1, now B-2)
	sta ,b -63		# arg0: fd
	lda [.word dpbuf]
	sta ,b -62		# arg1: buf
	lda ,b -3		# A = bufpos (was B-2, now B-3)
	sta ,b -61		# arg2: count
```

### 7. Libc csav.s (REPLACE)

**File:** `usr/src/lib/libc/nd100/crt/csav.s`

Replace entirely with the new csav from section 1 above. This is the user-space copy; must be identical to the kernel's csav.

### 8. Libc crt0.s (SAME as section 3)

**File:** `usr/src/lib/libc/nd100/csu/crt0.s`

Same changes as section 3 (user crt0.s).

---

## Verification Checklist

After making all changes:

1. **Search for ALL `B-076` / `B-0176` / `B-075` / `B-0175` / `B-074` / `B-0174` references** in the entire BSD tree. Every one is a hardcoded old-convention offset that needs updating.

2. **Search for ALL `.word 076` and `.word 0176`** -- these are frame sizes in non-leaf functions. Frame sizes of 076 (62) are fine (MIN_NNN). Frame sizes of 0176 (126) should be reviewed -- they may need to stay at 076 unless the function actually uses more than 62 words of locals.

3. **Any new hand-written leaf functions** must use the 7-instruction arg access prolog instead of hardcoded offsets.

4. **Any function that calls a leaf function** must place outgoing args at `B - (NNN + 1)` (its stkcallpos), not at a hardcoded offset.

5. **Recompile ALL C source** with the updated PCC compiler. The compiler now emits `.word NNN` with variable sizes and uses `B-2` as the first local instead of `B-1`.

---

## Quick Reference: Leaf Function Arg Access Pattern

```asm
# Standard prolog for leaf functions needing args:
	lda ,b -1		# A = caller's NNN (stored by csav)
	rinc da			# A = NNN + 1
	copy sa dt		# T = NNN + 1
	copy sb da		# A = B
	rsub st da		# A = B - (NNN + 1) = arg base
	copy sa dx		# X = arg base
	# arg0 at [X+0], arg1 at [X+1], arg2 at [X+2], etc.
```

Functions with no args (e.g., __fork, __wait, __sync) need NO changes.

## Quick Reference: Non-Leaf Outgoing Arg Placement

For a non-leaf function with frame size NNN (from its `.word NNN`):
```
stkcallpos = -(NNN + 1)
arg0 goes at B + stkcallpos     = B - (NNN + 1)
arg1 goes at B + stkcallpos + 1 = B - NNN
arg2 goes at B + stkcallpos + 2 = B - (NNN - 1)
```
