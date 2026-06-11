# Bug #119: comma operator's left operand hoisted out of while/for loops

## Summary

For `while (c = f(), cond) BODY` (and the equivalent `for` and
`do/while` forms), ccom emitted the comma operator's left operand
(`c = f()`, the per-iteration side effect) ONCE in the loop
preheader, and the back-edge re-tested only the right operand
(`cond`). The side effect was frozen, so the loop spun / overran.

The C standard requires the entire controlling expression --
including the comma's left operand and its side effects -- to be
re-evaluated on every iteration.

This is a regression introduced by the Bug #118 fix.

## Root Cause

Bug #118 made the COMOP case in `eve()` (cgram.y) emit the comma's
left operand eagerly via `ecomp()` whenever it is a user-visible
assignment:

```c
if (p1->n_op == ASSIGN && p1->n_left->n_op != TEMP) {
        ecomp(p1);        /* emit left side NOW */
        r = eve(p2);
}
```

That eager emission is correct for an `if` / expression statement
(the comma is evaluated exactly once). But a `while`/`for`
condition is evaluated by `eve()` BEFORE the loop-test label that
the back-edge targets is placed:

* `whprefix` (cgram.y) calls `eve($3)` and only afterwards does
  `plabel(contlab = getlab())`.
* `forprefix` evaluates the condition `.e` at grammar-reduction
  time, before its loop-test `plabel($$ = getlab())`.

So `ecomp(p1)` dropped the `c = f()` side effect into the
preheader, ahead of the loop-test label. The back-edge jumped past
it:

```
        jpl  _nextv          ; c = f()    <-- ONCE, in the preheader
        sta  ,b -7
Ltop:                        ; <-- back-edge target
        ... (cond) test ...  ; re-tests ONLY the comma's RHS
        ...
        jmp  Ltop            ; back-edge SKIPS `c = f()` above
```

## Fix

The whole comma must stay in the tree for loop conditions so that
`xcbranch()` emits it AFTER the loop-test label (inside the loop).
The compiler already has a flag, `in_loop_cond`, that marks "we are
evaluating a loop controlling expression" (added for Bug #114), and
that flag already suppresses the `extract_to_temp()` early reads
that motivated Bug #118's eager path. So in a loop condition,
keeping the comma as a tree is both correct AND safe.

Two changes in `cc/ccom/cgram.y`:

1. Gate the eager `ecomp()` on `!in_loop_cond`. When evaluating a
   loop condition, take the standard tree path
   (`buildtree(COMOP, p1, eve(p2))`) so the left operand is emitted
   by `xcbranch()` after the loop-test label.

2. Set `in_loop_cond` around the `for`-loop init/condition
   evaluation (it was previously set only for `while`). The
   condition's COMOP then stays a tree and `xcbranch()` in the
   `forprefix` action emits it after the loop-test label.

`do/while` needs no change: its condition is already evaluated at
the bottom of the loop body (inside the loop), so the eager
`ecomp()` lands in the correct place.

The Bug #118 `if`-statement case is unaffected: `in_loop_cond` is 0
there, so the eager-emit path is retained.

## Affected Patterns

* `while (c = getchar(), test(c)) ...` -- the Bourne shell read idiom
* `for (; c = next(), cond ; ) ...`
* `while (a = f(), b = g(), a + b < N) ...` -- multiple commas
* `while (sidefx(), cond) ...` -- bare-call left operand

## Tests

`tests/nd100/803_while_comma_cond` .. `809_while_comma_charptr`
(self-checking, run-level). All exercise loops whose controlling
expression is a comma operator and confirm the left operand runs
every iteration.

## Files Changed

* `cc/ccom/cgram.y` -- `eve()` COMOP gate + `forprefix` in_loop_cond
