/*
 * Fix #126/#127 regression guard: char-aligned struct copy into array elements
 * and deeply nested (all-char) structs, from a NAME/global source.
 *
 * Constant array indices only (variable-index whole-struct copy is a separate,
 * pre-existing STASG limitation).  Sources are globals/direct members; copies
 * whose source is a whole local nested struct are part of the #126 regression
 * covered separately.
 *
 * Returns 0 on success; non-zero identifies the first failing case.
 */

#define OKCH(x) (((x).e & 0377) == 0177 && ((x).k & 0377) == 025 && \
		 ((x).i & 0377) == 03 && ((x).q & 0377) == 034)

struct inner { char e, k, i, q; };

/* array of structs whose nested struct lands at odd offset 1 */
struct cell { char a; struct inner ch; } A[4];

/* three levels deep, all char; inner-most at cumulative offset 2 */
struct deep { char a; struct mid { char b; struct inner ch; } m; } D;

struct inner defs = { 0177, 025, 03, 034 };

int
main()
{
	/* constant-index array element copies from a global */
	A[0].a = 1; A[1].a = 2; A[2].a = 3; A[3].a = 4;
	A[0].ch = defs;
	A[2].ch = defs;
	if (!OKCH(A[0].ch)) return 1;
	if (!OKCH(A[2].ch)) return 2;
	if ((A[0].a & 0377) != 1) return 3;
	if ((A[1].a & 0377) != 2) return 4;
	if ((A[2].a & 0377) != 3) return 5;
	if ((A[3].a & 0377) != 4) return 6;
	if (OKCH(A[1].ch)) return 7;	/* A[1] was never copied */

	/* deeply nested member copy from a global: D.m.ch at offset 2 */
	D.a = 0252; D.m.b = 0125;
	D.m.ch = defs;
	if (!OKCH(D.m.ch)) return 8;
	if ((D.a & 0377) != 0252) return 9;
	if ((D.m.b & 0377) != 0125) return 10;

	/* overwrite and recopy */
	D.m.ch.e = 0;
	D.m.ch = defs;
	if (!OKCH(D.m.ch)) return 11;
	if ((D.m.b & 0377) != 0125) return 12;

	return 0;
}
