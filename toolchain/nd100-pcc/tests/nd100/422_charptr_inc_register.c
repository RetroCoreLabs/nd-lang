/* Register charptr increment: register char *s patterns.
 * This is the exact pattern from fputs/strlen that was
 * reported as broken in Bug 023.
 * Tests: register char *s; while (c = *s++) {...}
 */
char msg[20];

int reg_strlen(s)
register char *s;
{
	register int n;
	n = 0;
	while (*s) {
		n = n + 1;
		s = s + 1;
	}
	return n;
}

int reg_sum(s)
register char *s;
{
	register int sum;
	register int c;
	sum = 0;
	while (c = *s++) {
		sum = sum + c;
	}
	return sum;
}

int reg_copy(dst, src)
register char *dst;
register char *src;
{
	while (*src)
		*dst++ = *src++;
	*dst = 0;
	return 0;
}

main()
{
	char *p;
	char buf[20];

	p = msg;
	p[0] = 72; p[1] = 101; p[2] = 108;
	p[3] = 108; p[4] = 111; p[5] = 0;

	if (reg_strlen(msg) != 5) return 1;

	if (reg_sum(msg) != 500) return 2;

	reg_copy(buf, msg);
	p = buf;
	if (p[0] != 72) return 3;
	if (p[4] != 111) return 4;
	if (p[5] != 0) return 5;

	return 0;
}
