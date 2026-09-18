# Bug #120: non-trivial array index hoisted out of a loop condition

## Summary

For a loop whose controlling expression contains a non-trivial array
index that reads a variable reassigned each iteration -- e.g. the
2.11BSD Bourne-shell lexer idiom

```c
while (c = nextc(0), space(c))   /* space(c): ... && _ctype1[(c)&0377] & T_SPC */
```

ccom computed the index `(c)&0377` once in the loop preheader, stored
it to a stack temp, and the back-edge reused that frozen temp forever.
The loop spun / overran because the index never tracked `c`.

This is the same hoisting family as #114/#119 but a different
sub-expression (the array index) and a different mechanism (the
ND100 CLASSB register-pressure reducer in `clocal()`), so the #119
front-end fix did not cover it.

## Root cause

`arch/nd100/local.c` reduces CLASSB register pressure by extracting
non-trivial sub-expressions to a TEMP.  The extraction is emitted as a
separate statement via `ecomp()`.  When the extraction happens while
evaluating a loop controlling expression, `ecomp()` inserts that
statement at the current output position -- which is BEFORE the
loop-test label the back-edge jumps to.  If the extracted expression
reads a loop-modified variable, the value is frozen in the preheader.

Three sites performed this raw `ecomp()` extraction:

1. `extract_to_temp_at()` -- the general extractor (masked/compound/MUL
   indices, charptr arithmetic, comparisons).
2. `extract_divmod()` -- pulls out a MOD/DIV node (e.g. `tbl[c % 8]`).
3. The two-step index extraction inside the `UMUL` char-pointer
   handler.

## Fix

Introduce one loop-safe primitive, `spill_to_temp()`, and route all
three sites through it:

```c
static void
spill_to_temp(P1ND **pp, TWORD t)
{
	P1ND *p = *pp;
	P1ND *tmp1 = tempnode(0, t, p->n_df, p->n_ap);
	P1ND *tmp2 = tempnode(regno(tmp1), t, p->n_df, p->n_ap);

	if (in_loop_cond) {
		/* keep the computation inline: COMOP(ASSIGN(TEMP, expr), TEMP) */
		*pp = block(COMOP, buildtree(ASSIGN, tmp1, p), tmp2,
		    tmp2->n_type, tmp2->n_df, tmp2->n_ap);
	} else {
		ecomp(buildtree(ASSIGN, tmp1, p));   /* original behaviour */
		*pp = tmp2;
	}
}
```

Inside a loop condition (`in_loop_cond`, the flag set by the #114/#119
front-end work for while/for conditions) the value is still computed
into a TEMP first -- preserving the register-pressure reduction -- but
it stays inline in the condition tree as `COMOP(ASSIGN(TEMP, expr),
TEMP)`, so it is emitted after the loop-test label and re-evaluated
every iteration.  Outside loop conditions the behaviour is unchanged.

## Affected index shapes (all now re-evaluated each iteration)

* `arr[(c) & 0377]`  -- masked index (the reported case)
* `tbl[c % 8]`, `tbl[c / 2]`  -- DIV/MOD index
* `tbl[i + (c & 7)]`  -- compound multi-variable index
* `tbl[c * 2]`  -- MUL-scaled index (already correct, regression-guarded)

## Tests

`tests/nd100/813_loop_masked_index` (the reported reproducer, all
loop constructs), `814_loop_index_extract_variants` (while / for /
do-while / standalone / continue), `815_loop_index_extract_triggers`
(MUL / MOD / compound index).  All self-checking at run level.

## Files changed

* `arch/nd100/local.c` -- `spill_to_temp()` + reroute of the three
  extraction sites.
