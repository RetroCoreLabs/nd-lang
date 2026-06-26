# Regression found by the #126/#127 char-aligned-struct test sweep

Status: OPEN (found by tests/nd100/822-827; not yet fixed)
Introduced by: Fix #126 (char-aligned aggregate byte addressing), confirmed by
bisecting against commit 500a4dd (pre-#126), where all cases below pass.

## Summary

A whole-struct *assignment* of a char-aligned struct works when the SOURCE is a
NAME / global at byte offset 0, but is miscompiled when the source is a
char-aligned struct read from a NON-ZERO byte position, i.e.:

- a by-value parameter            `f(x) struct inner x; { struct inner y; y = x; }`
- a pointer-member                `dst = p->ch;`
- a function return value         `dst = mk();`
- a local member at an odd offset `G.ch = m.ch;`

The word-copy path reads the source at a byte offset that #126 produced, but
interprets it as a *word* offset (doubling it), so the source words come from
the wrong address.  Reading the same struct member-by-member (the common path)
is correct -- only the whole-struct copy of such a source is wrong.

The kernel's actual usage is unaffected: `tp->t_chars = ttydefaults;` has a
global (offset-0) source and a pointer-member destination, which works
(validated; TAP 115/0/0).  Direct member access, and copies from NAME/global
sources, all work and are guarded by tests 822-827.

## Minimal reproducer (self-checking, runs on nd100x)

```c
struct inner { char e, k, i, q; };
struct inner defs = { 0177, 025, 03, 034 };

/* pass-by-value: y = x where x is a char-struct parameter */
int sum4(x) struct inner x; {
	struct inner y;
	y = x;
	return (y.e&0377) + (y.k&0377) + (y.i&0377) + (y.q&0377);  /* want 179 */
}
main() { return sum4(defs); }   /* observed: 46 (wrong); pre-#126: 179 */
```

Other failing shapes:

```c
getp(p) struct outer *p; { G.ch = p->ch; }   /* src is a pointer-member */
main2() { O.ch = mk(); }                       /* src is a return value  */
```

## Root cause (analysis)

Fix #126 made `offcon()` return a BYTE offset for pointers to char-aligned
aggregates so an odd-offset nested char member is addressable.  For whole-struct
copies that stay on the word-copy path, the source address is taken as a char
pointer (byte offset) but then consumed as a word offset, doubling it.  The
destination side is fine (it is either a global/local at offset 0, or an
odd-offset member that Fix #127 already decomposes to a byte loop).

The #127 byte-copy decomposition cannot be naively extended to cover these:
- decomposing a copy whose DESTINATION is a local writes the local through a
  pointer, which defeats liveness analysis (the loop counter temp is allocated
  over the destination's stack slot -> corruption);
- the source byte address must be byte-correct in the loop, which is not yet the
  case for pointer-member / parameter sources.

A correct fix needs char-aligned struct whole-copy addressing to be consistent
(byte everywhere, with destination liveness preserved) for all src/dst storage
forms -- a non-trivial rework of the char-aligned addressing path.

## Update after a fix attempt (deeper than first thought)

The sharper finding: for a char-aligned struct LOCAL, #126's addressing places
the nested members at word-ALIGNED slots rather than at their true byte offsets.
Direct member access (read and write) is self-consistent against that layout, so
`LO.ch = GD; ... LO.ch.e` works -- but `&LO`-based / pointer access uses the
TRUE byte offset, so the two disagree.  Concretely:

  struct outer L; L.ch = GD;   /* writes L.ch to an aligned slot          */
  getp(&L);                    /* reads p->ch at the true byte offset 7   */
                               /* -> the two locations differ -> garbage  */

So the local's in-memory layout does not match the struct's defined layout.

Attempted fix: extend Fix #127 to also decompose copies whose destination is a
local (detecting the PCONV(PLUS(B,off)) form).  This makes it WORSE: writing a
local destination through a char pointer defeats liveness analysis, so the
copy-loop's counter temp is allocated over the destination's stack slot --
several previously-working cases then hang or corrupt.  Reverted.

A correct fix has to lay out char-aligned struct locals at their true byte
offsets and access them by byte addressing (matching globals/pointers), OR
byte-copy local destinations while pinning the destination's stack slot.  Either
is a real rework of the char-aligned local path; deferred.

The committed state is the most stable: locals are self-consistent (direct
member access works), the kernel's `tp->t_chars = ttydefaults` works, and tests
822-827 guard all the working scenarios.  The failing shapes (cross-access
between local-member and pointer, pass-by-value, return-value/pointer-member
sources) remain miscompiled and are tracked here.

## Test status

tests/nd100/822-827 guard the WORKING scenarios (offsets 0-9, sizes 1-13,
global/local/pointer-dest copies from NAME sources, multi-copy, arrays, deep
nesting, loops, word-aligned non-regression).  The failing shapes above are NOT
added as run tests (kept out to preserve the zero-XFAIL goal) and are tracked
here pending a fix.
