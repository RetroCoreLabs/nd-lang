/*
 * Bug #127: whole-struct assignment to a char-aligned nested struct at an
 * odd char offset wrote zeros (the copy went nowhere).
 *
 * Follow-on to #126.  With char packing (2 chars/word) a struct whose members
 * are all char is char-aligned and can begin at an odd char offset.  The
 * default word-by-word struct copy uses a word pointer, which cannot encode a
 * mid-word base, so it copied to the wrong place (or nowhere).  2.11BSD's
 * ttychars() is just tp->t_chars = ttydefaults; with t_chars at odd offset 7,
 * so every control char came back 0.
 *
 * Fix: decompose a char-aligned aggregate copy into per-byte char copies,
 * which use the (word base, byte index) addressing fixed in #126.
 *
 * Run-level self-check: returns 0 on success.
 */

struct inner { char e, k, i, q; };
struct outer { char a, b, c, d, e2, f, g; struct inner ch; } O; /* ch at 7 (odd) */
struct mid { char a; struct inner ch; } M;                      /* ch at 1 (odd) */
struct even { char a, b; struct inner ch; } E;                  /* ch at 2 (even) */

struct inner defs = { 0177, 025, 03, 034 };

/* through a pointer: the ttychars() shape */
setp(p)
	struct outer *p;
{
	p->ch = defs;
}

int
main()
{
	O.ch = defs;
	if ((O.ch.e & 0377) != 0177)
		return 1;
	if ((O.ch.k & 0377) != 025)
		return 2;
	if ((O.ch.i & 0377) != 03)
		return 3;
	if ((O.ch.q & 0377) != 034)
		return 4;

	M.ch = defs;
	if ((M.ch.e & 0377) != 0177 || (M.ch.q & 0377) != 034)
		return 5;

	E.ch = defs;
	if ((E.ch.e & 0377) != 0177 || (E.ch.q & 0377) != 034)
		return 6;

	/* copy through a pointer (ttychars) */
	O.ch.e = 0;
	O.ch.q = 0;
	setp(&O);
	if ((O.ch.e & 0377) != 0177 || (O.ch.q & 0377) != 034)
		return 7;

	/* make sure the copy did not spill into neighbours */
	O.g = 0x55;
	O.ch = defs;
	if ((O.g & 0377) != 0x55)
		return 8;

	return 0;
}
