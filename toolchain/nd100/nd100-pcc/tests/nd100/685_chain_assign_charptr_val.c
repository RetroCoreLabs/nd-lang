/*
 * Test 685: Chain assignment of non-NULL char* through struct members.
 * Extends test 684 with non-zero values and 3-way chains.
 *
 * Checks:
 *  1 - chain assign non-null: ptr word addr wrong
 *  2 - chain assign non-null: ptr byte sel wrong
 *  3 - chain assign non-null: base word addr wrong
 *  4 - chain assign non-null: base byte sel wrong
 *  5 - 3-way chain: first member wrong
 *  6 - 3-way chain: second member wrong
 *  7 - 3-way chain: third member wrong
 * 21 - all pass
 */

struct iob {
	int cnt;
	char *p1;
	char *p2;
	char *p3;
	int flag;
};

chain2(iop, cp)
	struct iob *iop;
	char *cp;
{
	iop->p2 = iop->p1 = cp;
}

chain3(iop, cp)
	struct iob *iop;
	char *cp;
{
	iop->p3 = iop->p2 = iop->p1 = cp;
}

main()
{
	struct iob f;
	int *w;
	char buf[4];
	char *cp;

	buf[0] = 65;
	buf[1] = 66;

	cp = &buf[0];
	w = (int *)&f;

	/* poison */
	w[0] = 077777;
	w[1] = 077777;
	w[2] = 077777;
	w[3] = 077777;
	w[4] = 077777;
	w[5] = 077777;
	w[6] = 077777;

	/* 2-way chain with non-null */
	chain2(&f, cp);

	/* p1 at words 1-2, p2 at words 3-4 */
	if (w[1] != w[3]) return 1;
	if (w[2] != w[4]) return 2;

	/* verify the pointer actually works */
	if (*f.p1 != 65) return 3;
	if (*f.p2 != 65) return 4;

	/* poison again */
	w[1] = 077777;
	w[2] = 077777;
	w[3] = 077777;
	w[4] = 077777;
	w[5] = 077777;
	w[6] = 077777;

	/* 3-way chain */
	chain3(&f, cp);

	if (w[1] != w[3]) return 5;
	if (w[3] != w[5]) return 6;
	if (*f.p3 != 65) return 7;

	return 21;
}
