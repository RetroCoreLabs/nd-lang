To: ND-100 BSD 2.11 port team
From: PCC team
Date: 2026-06-12
Subject: RE: Loop-index hoist (Bourne shell lexer) -- FIXED + a hard cast change you must know about

## 1. The loop-index hoist is fixed

`while (c = nextc(0), _ctype1[(c)&0377] & T_SPC)` now re-evaluates the
masked index every iteration.  Both the comma-condition form and the
standalone form `while (arr[(c)&0377]&M) c = nextv();` track `c`
correctly.  Your reproducer passes:

```
bad()  -> 170 (expected 170 = 'x')   PASS
good() -> 170 (expected 170 = 'x')   PASS
```

Root cause was NOT the backend LICM pass -- it was the ND100 front-end
CLASSB register-pressure reducer extracting the array index to a stack
temp via ecomp(), which landed in the loop preheader ahead of the
back-edge target.  Three extraction sites had it; all now keep the
computation inline inside the loop condition.

The new compiler is already installed -- just rebuild the shell.  The
space() / word.c / service.c / macro.c / io.c / print.c read loops will
tokenize correctly now.

## 2. Breaking change you must act on: char* -> non-char* casts are now a hard error

We removed the -Wno-error=charptr-cast escape hatch.  A char* -> int* /
struct* cast drops the byte-offset word and NO LONGER COMPILES -- there
is no override.

This kills the generic qsort/bcopy idiom where a callback takes char*
and casts to the element type, e.g.:

```c
int cmp(a, b) char *a, *b; { struct foo *x = (struct foo *)a; ... }   /* now a hard error */
```

Any kernel/libc code doing (int *)charptr or (struct *)charptr must be
reworked to carry the correct pointer type (or use caddr_t = int for a
bare word address).  Please grep the tree for (int *) / (struct ...)
casts applied to char*/caddr_t sources and the qsort/bsort/bcopy
callbacks before your next build -- they will fail to compile.

## 3. Heads-up (not fixed): variable-index struct copy

`d[j+1] = d[j]` with a computed index miscompiles on ND100 -- only
constant-index struct copy is reliable.  So a struct-array sort that
shifts elements by computed index will not work yet.  Avoid it in
kernel code for now; we have it logged.

## Status

Full PCC regression suite: 810 passed, 0 failed at compile and run
level.
