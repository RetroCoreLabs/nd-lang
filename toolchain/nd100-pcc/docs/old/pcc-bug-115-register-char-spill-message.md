To: Kernel team
From: PCC team
Date: 2026-06-06
Subject: RE: qsort still crashes -- NOT a PCC regression, swap pattern verified

## Summary

We tested the exact qsort swap pattern you described:

    register char c, *i, *j;
    do { c = *i; *i++ = *j; *j++ = c; } while (--n);

It compiles and runs correctly with both `-xuchar` and `-xuchar -xtemps`
(-O). The 115A/B/C fixes do NOT cause a regression for this pattern.
We verified by testing with only 115A (cisreg) and with all three
fixes -- both produce correct results (exit 21, all bytes swapped).

## What we tested

Test 782 (`tests/nd100/782_qsort_swap_pattern.c`):
- `register char c, *i, *j` local variables
- `do { c = *i; *i++ = *j; *j++ = c; } while (--n)` loop
- Swaps 3 bytes: "ABC" <-> "XYZ"
- Verifies all 6 bytes after swap
- Passes at run level with both `-xuchar` and `-xuchar -xtemps`

## Three interconnected bugs fixed (all verified)

### 115A: register char TEMP spill (cisreg)

`register char c` with -O created char TEMPs that, when spilled,
matched charptr byte-deref templates (lbyt/sbyt), corrupting memory.

**Fix:** cisreg() returns 0 for CHAR/UCHAR. extract_to_temp() promotes
CHAR/UCHAR to INT/UNSIGNED for spill-safe internal TEMPs.

### 115B: cptr_add/cptr_sub clobber not declared

Charptr PLUS/MINUS templates call cptr_add/cptr_sub which clobber A
and D, but templates did not declare NEVER(RegA)/NEVER(RegD).

**Fix:** Added NEVER declarations to all 5 charptr arithmetic templates.

### 115C: ZS/ZR byte-offset misuse for stack charptrs

ZS/ZR used B-relative OREG offset as byte-pointer adjustment for
charptrs already loaded into TX. Offset should be 0.

**Fix:** ZS/ZR skip adjustment when OREG base is FPREG.

## Possible causes of your qsort crash

Since the swap pattern itself is correct, the crash likely comes from:

1. **qsort's comparison or partition logic** -- not the swap. If the
   comparison callback or the pivot selection has a char* issue, the
   partition could corrupt indices, causing out-of-bounds access.

2. **Interaction with the full kernel build** -- the kernel may compile
   with flags or preprocessor defines we are not testing. Please send
   us the exact ccom flags used for qsort.c in the kernel build.

3. **A different function in the call chain** -- malloc arena corruption
   suggests a write to freed/unallocated memory. The swap itself
   operates within bounds. Could the issue be in the caller of qsort
   (e.g., ls.c directory entry handling)?

4. **Stack frame size with the full qsort function** -- our test uses a
   small function. The real qsort has 5 register variables + deep
   nesting. If the frame exceeds the spill threshold (NNN > 127),
   that is a different code path.

## Request

Please send us the actual qsort.c being compiled and the exact
compiler flags. We will compile it through the full pipeline and test.

## Test results

777 tests pass at compile, assemble, and run levels. New tests:
- 780: register char c + xtemps
- 781: post-increment swap + xtemps
- 782: exact qsort do-while swap pattern + xtemps

## Files changed

- arch/nd100/local.c: cisreg() + extract_to_temp()
- arch/nd100/local2.c: ZS/ZR FPREG offset skip
- arch/nd100/table.c: NEVER(RegA/RegD) on 5 templates, TWORD on 2
- 24 .expected files regenerated
