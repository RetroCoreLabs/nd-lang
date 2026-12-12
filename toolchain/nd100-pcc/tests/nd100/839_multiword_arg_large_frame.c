/*
 * Multi-word arguments passed from a function with a LARGE local frame,
 * so stkcallpos = -(NNN+1) falls in the far zone (< -128) and the
 * outgoing argument store goes through the far-B-relative address
 * computation.  Verifies the callee still reads the argument from the
 * correct slot and returns cleanly.  Returns 0 on success, else the
 * first failing check number.
 */

char buf[16];

char
first(x)
char *x;
{
	return *x;
}

long
sum2(a, b)
long a;
long b;
{
	return a + b;
}

int
big(cp, lv)
char *cp;
long lv;
{
	char pad[400];
	int i;
	char r;
	long s;

	for (i = 0; i < 400; i++)
		pad[i] = i;
	r = first(cp);			/* far-zone char* arg store */
	s = sum2(lv, lv);		/* far-zone long arg store */
	if (pad[7] != 7) return 1;	/* frame not clobbered */
	if (r != 30) return 2;		/* buf[3] = 30 */
	if (s != 246912L) return 3;
	return 0;
}

main()
{
	int i;

	for (i = 0; i < 16; i++)
		buf[i] = i * 10;
	return big(buf + 3, 123456L);
}
