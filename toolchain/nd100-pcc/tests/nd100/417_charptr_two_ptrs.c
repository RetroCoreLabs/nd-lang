/* Two simultaneous charptrs: copy loop, swap, compare.
 * Tests CLASSB register pressure (2 TX pairs needed).
 */
char src[8];
char dst[8];

int test_copy()
{
	char *s, *d;
	int i;

	s = src;
	for (i = 0; i < 8; i++)
		s[i] = i + 65;

	s = src;
	d = dst;
	for (i = 0; i < 8; i++)
		*d++ = *s++;

	d = dst;
	if (d[0] != 65) return 1;
	if (d[3] != 68) return 2;
	if (d[7] != 72) return 3;
	return 0;
}

int test_swap()
{
	char *p, *q;
	int tmp;

	p = src;
	p[0] = 10;
	p[1] = 20;

	p = src;
	q = src;
	q = q + 1;

	tmp = *p;
	*p = *q;
	*q = tmp;

	p = src;
	if (p[0] != 20) return 10;
	if (p[1] != 10) return 11;
	return 0;
}

main()
{
	int r;
	r = test_copy();
	if (r) return r;
	r = test_swap();
	if (r) return r;
	return 0;
}
