/*
 * Bug: Cannot generate code, op U* in large frames
 * Status: XFAIL (compiler error)
 *
 * When frame exceeds ~123 words (long pad[49] + char types[50]),
 * the spill path generates OREG with indirect P-relative addressing
 * that no UMUL template can match for char pointer dereference.
 *
 * Error: "Cannot generate code, node ... op U*"
 * The spill OREG produces NAME i [.word LL_ovf+N] which is not
 * a valid shape for the UMUL charptr templates.
 *
 * Reproducer from: ctime.c, ps.c, ed.c, tar.c, write.c, od.c
 * See also: ~/repos/bsd211_481/tools/pcc-bug-ustar-large-frame.md
 */

int test(buf, n)
char *buf;
int n;
{
	register char *p;
	register int i;
	long pad[49];  /* pushes frame over spill threshold */
	char types[50];
	int sum;

	pad[0] = 0;
	p = buf;
	for (i = 0; i < n; ++i)
		types[i] = (unsigned char) *p++;

	sum = 0;
	for (i = 0; i < n; ++i)
		sum = sum + types[i];
	return sum;
}

int main()
{
	int r;
	r = test("ABCDE", 5);
	/* A=65 B=66 C=67 D=68 E=69, sum=335 */
	if (r != 335) return 1;
	return 0;
}
