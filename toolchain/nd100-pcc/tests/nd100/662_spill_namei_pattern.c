/*
 * Test 662: Simulate namei() corruption pattern.
 *
 * Mimics the exact namei layout: large frame with struct pointer
 * and int counter in near zone, large buffer + directory struct
 * in far zone. Directory scan loop with struct access via pointer,
 * multiple function calls. Verifies near-zone ep and entryoffset
 * after each operation.
 *
 * This is the pattern that exposed the namei B-9/B-10
 * corruption found via live kernel debugging.
 */

struct direct {
	int d_ino;
	int d_reclen;
	int d_namlen;
};

int g_result;

int
rdwri_stub(buf, len, flag)
	int *buf;
	int len;
	int flag;
{
	/* Simulate successful I/O */
	return 0;
}

int
blkatoff_stub(off, res)
	long off;
	int *res;
{
	/* Simulate block lookup - return success */
	*res = 1;
	return 0;
}

int
test_namei(dirbuf, bufsz)
	int *dirbuf;
	int bufsz;
{
	int pad[110];
	struct direct dent;
	int entryoffsetinblock;
	int ep_val;
	int nflag;
	long offset;
	int err;
	int i;

	/* Initialize near-zone vars */
	entryoffsetinblock = 0;
	ep_val = 0;
	nflag = 1;
	offset = 0;

	/* Fill far-zone pad (pushes locals into far zone) */
	i = 0;
	while (i < 110) {
		pad[i] = i + 42;
		i = i + 1;
	}

	/* Verify near-zone after far-zone fill */
	if (entryoffsetinblock != 0) return 1;
	if (ep_val != 0) return 2;

	/* Simulate blkatoff call (passes long arg = STD) */
	err = blkatoff_stub(offset, &ep_val);
	if (err != 0) return 3;

	/* Verify near-zone after function call with long arg */
	if (entryoffsetinblock != 0) return 4;

	/* Directory scan loop */
	while (entryoffsetinblock < bufsz) {
		struct direct *dep;
		int reclen;

		dep = (struct direct *)(dirbuf + entryoffsetinblock);
		reclen = dep->d_reclen;

		if (reclen == 0) return 5;

		/* Struct member copy */
		dent.d_ino = dep->d_ino;
		dent.d_reclen = dep->d_reclen;
		dent.d_namlen = dep->d_namlen;

		/* Accumulate result */
		g_result = g_result + dent.d_namlen;

		/* Advance */
		entryoffsetinblock = entryoffsetinblock + reclen;

		/* Near-zone integrity check inside loop */
		if (ep_val != 1) return 6;
	}

	/* Final near-zone check */
	if (entryoffsetinblock != bufsz) return 7;
	if (ep_val != 1) return 8;

	/* Verify far-zone pad survived */
	if (pad[0] != 42) return 9;
	if (pad[109] != 109 + 42) return 10;

	return 0;
}

/* 3 directory entries: reclen sums to 9 */
int testdir[] = {
	6, 3, 1,   /* ino=6 reclen=3 namlen=1 */
	2, 3, 2,   /* ino=2 reclen=3 namlen=2 */
	7, 3, 7    /* ino=7 reclen=3 namlen=7 */
};

main()
{
	g_result = 0;
	return test_namei(testdir, 9);
}
