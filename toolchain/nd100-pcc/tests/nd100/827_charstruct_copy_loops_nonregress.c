/*
 * Fix #127 regression: char-aligned struct copies inside C loops, plus
 * non-regression checks that word-aligned struct copies and offset-0 char
 * struct copies still use the (correct) word path.
 *
 * Returns 0 on success; non-zero identifies the first failing case.
 */

struct inner { char e, k, i, q; };
struct cell { char a; struct inner ch; } A[6];
struct inner defs = { 0177, 025, 03, 034 };

/* word-aligned struct (has an int) -- must keep the word-copy path */
struct wstr { int x; char c; long l; } W, WD;

/* char struct at offset 0 (word-aligned position) -- word-copy path */
struct inner T0, T0D;

int
good(p)
	struct inner *p;
{
	return (p->e & 0377) == 0177 && (p->k & 0377) == 025 &&
	    (p->i & 0377) == 03 && (p->q & 0377) == 034;
}

int
main()
{
	int i;

	/* copy a char struct at an odd offset inside a for loop */
	for (i = 0; i < 6; i++) {
		A[i].a = i + 1;
		A[i].ch = defs;
	}
	for (i = 0; i < 6; i++) {
		if (!good(&A[i].ch))
			return 1;
		if ((A[i].a & 0377) != i + 1)
			return 2;
	}

	/* same in a while loop */
	i = 0;
	while (i < 6) {
		A[i].ch.e = 0;
		A[i].ch = defs;
		i = i + 1;
	}
	for (i = 0; i < 6; i++) {
		if (!good(&A[i].ch))
			return 3;
	}

	/* non-regression: word-aligned struct copy (offset 0, word path) */
	WD.x = 0x1234;
	WD.c = 0x55;
	WD.l = 0x10000L + 7L;
	W = WD;
	if (W.x != 0x1234) return 4;
	if ((W.c & 0377) != 0x55) return 5;
	if (W.l != 0x10000L + 7L) return 6;

	/* non-regression: char struct at offset 0 (word path) */
	T0D = defs;
	T0 = T0D;
	if (!good(&T0)) return 7;

	return 0;
}
