/*
 * Bug #120 regression: a masked array index arr[(c) & 0377] used in a
 * loop condition must NOT be hoisted out of the loop when the index
 * variable c is reassigned every iteration.
 *
 * The CLASSB register-pressure reduction in clocal() extracted the
 * index to a TEMP via ecomp(), which emitted the computation BEFORE
 * the loop-test label.  With c = nextv() advancing each iteration, the
 * frozen index read the same (stale) element forever.
 *
 * This is the 2.11BSD Bourne-shell lexer pattern:
 *   while (c = nextc(0), space(c))   where space(c) is
 *   ... && _ctype1[(c)&0377] & T_SPC.
 *
 * main() returns the number of FAILED sub-tests (exit 0 == all pass).
 */

char arr[256];
int gi;
char ibuf[8];

int
nextv()
{
	return ibuf[gi++];
}

/* MASKED index in the loop condition -- the bug */
int
bad()
{
	register char c;

	while (c = nextv(), (c & 0200) == 0 && arr[(c) & 0377] & 04)
		;
	return (c);
}

/* PLAIN index, same loop -- always compiled correctly (control) */
int
good()
{
	register char c;

	while (c = nextv(), (c & 0200) == 0 && arr[c] & 04)
		;
	return (c);
}

/* the standalone form: while (arr[(c)&0377] & M) c = nextv(); */
int
standalone()
{
	register char c;
	int n;

	c = ibuf[0];
	n = 0;
	while (arr[(c) & 0377] & 04) {
		c = nextv();
		n++;
		if (n > 50)
			break;
	}
	return (c);
}

int
main()
{
	int rb, rg, rs, fails;

	arr[040] = 04;		/* classify space (040) as T_SPC */
	ibuf[0] = 040;		/* ' ' */
	ibuf[1] = 040;		/* ' ' */
	ibuf[2] = 0170;		/* 'x' */
	ibuf[3] = 0;

	fails = 0;

	gi = 0;
	rb = bad();
	if ((rb & 0377) != 0170)
		fails++;	/* must skip the two spaces, stop at 'x' */

	gi = 0;
	rg = good();
	if ((rg & 0377) != 0170)
		fails++;

	gi = 1;			/* ibuf[0] already loaded into c below */
	rs = standalone();
	if ((rs & 0377) != 0170)
		fails++;

	return fails;
}
