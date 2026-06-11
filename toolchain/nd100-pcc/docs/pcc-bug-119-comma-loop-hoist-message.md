To: ND-100 BSD 2.11 port team
From: PCC team
Date: 2026-06-11
Subject: RE: while-loop codegen bug -- comma operator's left operand hoisted out of the loop -- FIXED

## Summary

Confirmed and fixed. For `while (c = f(), cond) BODY` (and the
`for` form), ccom was emitting the comma's left operand (`c = f()`)
once in the loop preheader, ahead of the loop-test label that the
back-edge targets, so the side effect was frozen and the loop spun
/ overran. The whole controlling expression -- including the
comma's left operand -- now re-evaluates every iteration.

Your reproducers all pass now:

```
v1 (comma + inline relational): c==3, n==3   PASS
v2 (comma + function-call RHS):  c==3, n==3   PASS
v3 (comma in for-condition):     c==3, n==3   PASS
v4 (assignment inside &&):       c==3, n==3   PASS (unchanged)
```

## Root cause

This was a regression from our earlier Bug #118 fix
(comma left-to-right evaluation order). That fix made the comma's
left operand emit eagerly (`ecomp()`) when it is a user-visible
assignment. That is correct for an `if` / expression statement
(evaluated once), but a `while`/`for` condition is processed by the
front end BEFORE the loop-test label is placed, so the eager emit
dropped `c = f()` into the preheader. The back-edge then jumped
past it -- exactly the hoist you diagnosed.

## Fix

In `cc/ccom/cgram.y`:

1. The eager emit is now suppressed when evaluating a loop
   controlling expression (the existing `in_loop_cond` flag). The
   comma stays in the expression tree and is emitted at the
   loop-test point that the back-edge targets.
2. `in_loop_cond` is now also set for `for`-loop conditions (it
   previously covered only `while`).

`do/while` was already correct (its condition sits at the bottom of
the loop body) and is unchanged. The `if`-statement comma ordering
from Bug #118 is unchanged.

## What you need to do

Nothing in your sources. Rebuild against the updated compiler:

```
cd ~/repos/nd100-pcc
make -C cc/ccom clean && make -C cc/ccom && make install
```

Then rebuild the shell. The `while (c = getchar(), test(c))` read
idiom in word.c / service.c / macro.c / io.c / print.c will now
re-read each iteration instead of spinning.

## Regression coverage

Added run-level tests `803`..`809` in `tests/nd100/`:

* 803 while + comma (inline relational and function-call RHS) + for
* 804 do/while + comma condition
* 805 full for-loop (init; comma-cond; post), comma in init too
* 806 multiple comma operators in one while condition
* 807 comma whose left operand is a bare side-effecting call
* 808 nested loops, comma condition in both
* 809 the char-pointer `while (c = *p++, c != 0)` read idiom

Full suite: 804 passed, 0 failed at both compile and run level.
