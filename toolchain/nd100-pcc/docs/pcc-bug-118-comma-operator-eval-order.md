# Bug #118: Comma operator evaluates right side before left side

## Summary

`(f = standin, f->fnxt != f->fend)` reads `f->fnxt` and `f->fend`
using the OLD value of `f`, not the freshly assigned `standin`.
The C standard requires left-to-right evaluation of the comma
operator.

## Root Cause

In `eve()` (cgram.y), the COMOP case evaluates both sides of the
comma as tree transformations:

```c
p1 = eve(p1);                        /* left side */
r = buildtree(p->n_op, p1, eve(p2)); /* right side */
```

During `eve(p2)`, `clocal()` calls `classb_reduce()` for charptr
comparisons, which calls `extract_to_temp()`.  `extract_to_temp()`
calls `ecomp()` to emit the extracted charptr reads as separate
statements IMMEDIATELY.  These reads happen BEFORE the left side
of the comma (`f = standin`) has been emitted, so they use the
OLD value of `f`.

## Fix

In `eve()` COMOP handling, emit the left side via `ecomp()` before
evaluating the right side:

```c
ecomp(eve(p1));   /* emit left side immediately */
r = eve(p2);      /* now evaluate right side (safe) */
```

This ensures all side effects of the comma's left side are visible
when the right side is processed by `clocal`/`classb_reduce`.

## Affected Patterns

Any comma expression where:
- The left side assigns to a pointer variable
- The right side dereferences that pointer through charptr members
- `classb_reduce` fires on the right side (charptr comparison)

Example: `(f = standin, f->fnxt != f->fend)` in the Bourne shell's
readc() function.

## Files Modified

- `cc/ccom/cgram.y` - eve() COMOP case (~5 lines changed)

## Test

- `tests/nd100/801_comma_eval_order.c` - verifies comma operator
  evaluates left side before right side accesses charptr struct
  members

## Test Results

796 tests: 796 PASS, 0 FAIL, 0 XFAIL at both compile and run levels.
