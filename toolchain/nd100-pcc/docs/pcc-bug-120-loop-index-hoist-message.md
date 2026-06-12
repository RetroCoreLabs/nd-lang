To: ND-100 BSD 2.11 port team
From: PCC team
Date: 2026-06-12
Subject: RE: LICM hoists a masked array index out of a loop that reassigns c -- FIXED

## Summary

Confirmed and fixed.  Your diagnosis was correct in symptom (the
masked index `(c)&0377` was computed once before the loop and frozen)
though the mechanism is not the backend LICM pass -- it is the ND100
front-end CLASSB register-pressure reducer extracting the index to a
stack temp via `ecomp()`, which lands BEFORE the loop-test label.

Your reproducer now passes:

```
bad()  -> 170 (expected 170 = 'x')   PASS
good() -> 170 (expected 170 = 'x')   PASS
```

Both the comma-condition form `while (c = nextv(), arr[(c)&0377]&M)`
and the standalone form `while (arr[(c)&0377]&M) c = nextv();` now
re-evaluate the index every iteration.

## Root cause

`clocal()` in `arch/nd100/local.c` extracts non-trivial array indices
to a TEMP to relieve CLASSB (char-pointer) register pressure.  The
extraction was emitted as a separate `ecomp()` statement.  In a loop
controlling expression that statement is inserted in the preheader,
ahead of the back-edge target, so an index that reads a loop-modified
variable is computed once and frozen.  Three extraction sites had this
flaw (the general extractor, the DIV/MOD extractor, and the
char-pointer index two-step).

## Fix

A single loop-safe primitive now backs all three sites.  Inside a loop
condition the extracted value is kept inline in the tree as
`COMOP(ASSIGN(TEMP, index), TEMP)` instead of being emitted early, so
it is re-evaluated each iteration while still cutting register
pressure.  Outside loop conditions behaviour is unchanged.

## What you need to do

Nothing in your sources.  Rebuild and reinstall the compiler:

```
cd ~/repos/nd100-pcc
make -C cc/ccom clean && make -C cc/ccom && make install
```

Then rebuild the shell -- the `_ctype1[(c)&0377] & T_SPC` lexer
classification in `space()`/`word.c`/`service.c` will track each
character now.

## Important: char* -> non-char* casts are now a hard error

Separately, while validating this we removed the
`-Wno-error=charptr-cast` escape hatch from the test suite.  A
`char *` -> `int *` / `struct *` cast drops the byte-offset word and is
now a hard compile error on ND-100 (no override).  This means the
classic generic-`qsort`/`bcopy` idiom where a callback takes `char *`
and casts to the element type will no longer compile.  Code doing
`(int *)charptr` must be reworked to carry the correct pointer type (or
use caddr_t = int for word addresses).  Heads-up in case any shell or
libc code relied on it.

## Regression coverage

Added run-level tests 813-815 in `tests/nd100/`: masked index across
all loop constructs, plus DIV/MOD/MUL/compound index shapes.  Full
suite: 810 passed, 0 failed at both compile and run level.
