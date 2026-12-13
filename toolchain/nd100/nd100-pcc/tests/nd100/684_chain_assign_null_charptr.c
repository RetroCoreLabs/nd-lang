/*
 * Test 684: Chain assignment of NULL to char* struct members.
 * Regression test for PCC Bug #110.
 *
 * iop->_base = iop->_ptr = 0 must zero BOTH words of each
 * char* member.  Without the clocal() chain decomposition,
 * X is used both as the null pointer low word (0) and as
 * the struct base register, clobbering the zero.
 *
 * Checks:
 *  1 - chain assign: _ptr word 0 (word addr) not zero
 *  2 - chain assign: _ptr word 1 (byte sel) not zero
 *  3 - chain assign: _base word 0 not zero
 *  4 - chain assign: _base word 1 not zero
 *  5 - separate assign check failed
 *  6 - chain and separate results differ
 * 21 - all pass
 */

struct file {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
};

/* word-level access to verify both words of char* */
check_null(p, off)
	int *p;
	int off;
{
	/* p[off] should be 0, p[off+1] should be 0 */
	if (p[off] != 0)
		return 1;
	if (p[off + 1] != 0)
		return 2;
	return 0;
}

chain_assign(iop)
	struct file *iop;
{
	iop->base = iop->ptr = 0;
}

sep_assign(iop)
	struct file *iop;
{
	iop->ptr = 0;
	iop->base = 0;
}

main()
{
	struct file f1, f2;
	int *w1, *w2;
	int r;

	/* poison all fields so we can detect incomplete zeroing */
	w1 = (int *)&f1;
	w2 = (int *)&f2;
	w1[0] = 077777;
	w1[1] = 077777;
	w1[2] = 077777;
	w1[3] = 077777;
	w1[4] = 077777;
	w1[5] = 077777;

	w2[0] = 077777;
	w2[1] = 077777;
	w2[2] = 077777;
	w2[3] = 077777;
	w2[4] = 077777;
	w2[5] = 077777;

	/* test chain assignment */
	chain_assign(&f1);

	/* check _ptr (words 1-2): both must be 0 */
	r = check_null(w1, 1);
	if (r == 1) return 1;
	if (r == 2) return 2;

	/* check _base (words 3-4): both must be 0 */
	r = check_null(w1, 3);
	if (r == 1) return 3;
	if (r == 2) return 4;

	/* test separate assignment for comparison */
	sep_assign(&f2);
	r = check_null(w2, 1);
	if (r != 0) return 5;
	r = check_null(w2, 3);
	if (r != 0) return 5;

	/* verify chain and separate produce identical results */
	if (w1[1] != w2[1]) return 6;
	if (w1[2] != w2[2]) return 6;
	if (w1[3] != w2[3]) return 6;
	if (w1[4] != w2[4]) return 6;

	return 21;
}
