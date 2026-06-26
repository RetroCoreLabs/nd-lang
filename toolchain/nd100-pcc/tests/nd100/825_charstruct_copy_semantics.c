/*
 * Fix #126/#127 regression guard: multiple char-aligned struct copies in one
 * function (the case that crashed the rejected helper-call approach), and
 * copies from a top-level (word-aligned) source.
 *
 * NB: struct pass-by-value and struct return of a char-aligned struct, and
 * any whole-struct copy whose source is a pointer-member or a return value,
 * are a known #126 regression covered/reported separately, not here.
 *
 * Returns 0 on success; non-zero identifies the first failing case.
 */

#define OKCH(x) (((x).e & 0377) == 0177 && ((x).k & 0377) == 025 && \
		 ((x).i & 0377) == 03 && ((x).q & 0377) == 034)

struct inner { char e, k, i, q; };
struct mid { char a; struct inner ch; char tail; } M;
struct outer { char a, b, c, d, e2, f, g; struct inner ch; char tail; } O;

struct inner defs = { 0177, 025, 03, 034 };

int
main()
{
	struct inner a, b;

	/* several char-struct copies in one function (helper path crashed) */
	M.tail = 0252; O.tail = 0125;
	M.ch = defs;
	O.ch = defs;
	if (!OKCH(M.ch)) return 1;
	if (!OKCH(O.ch)) return 2;
	if ((M.tail & 0377) != 0252) return 3;
	if ((O.tail & 0377) != 0125) return 4;

	/* top-level local copies, then into odd-offset members from globals */
	a = defs;
	if (!OKCH(a)) return 5;
	b = a;
	if (!OKCH(b)) return 6;

	/* re-copy several times (loop-free repetition) */
	O.ch.e = 0; O.ch = defs;
	M.ch.e = 0; M.ch = defs;
	if (!OKCH(O.ch) || !OKCH(M.ch)) return 7;

	return 0;
}
