/*
 * Test 644: Struct initialized from global then used in loop.
 *
 * This mimics the namei pattern: large frame, struct copy from
 * global to local (Zk), then a loop that reads struct members.
 * Tests that the struct copy goes to _ovf and the loop reads
 * from _ovf consistently.
 */

struct direct {
	int d_ino;
	int d_reclen;
	int d_namlen;
};

struct direct zeroed = { 0, 0, 0 };

int printf();

int
test_namei_pattern(buf, bufsz)
	int *buf;
	int bufsz;
{
	int pad[118];
	struct direct dent;
	int entryoff;
	int count;
	int i;

	i = 0;
	while (i < 118) {
		pad[i] = i;
		i = i + 1;
	}

	/* Init struct from global (Zk path) */
	dent = zeroed;
	entryoff = 0;
	count = 0;

	/* Loop over buffer as directory entries */
	while (entryoff < bufsz) {
		struct direct *ep;

		ep = (struct direct *)(buf + entryoff / 2);

		if (ep->d_reclen == 0)
			return 1;  /* bad reclen */

		/* Accumulate name lengths */
		count = count + ep->d_namlen;
		entryoff = entryoff + ep->d_reclen;
	}

	/* Verify pad */
	if (pad[0] != 0)
		return 2;
	if (pad[117] != 117)
		return 3;

	return 0;
}

/* Test directory data: 3 entries */
int testdir[] = {
	6, 8, 1,  0,		/* ino=6 reclen=8 namlen=1 pad */
	2, 12, 2, 0, 0, 0,	/* ino=2 reclen=12 namlen=2 + padding */
	7, 16, 7, 0, 0, 0, 0, 0 /* ino=7 reclen=16 namlen=7 + padding */
};

main()
{
	return test_namei_pattern(testdir, 36);
}
