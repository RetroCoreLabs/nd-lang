/* Charptr pre/post decrement: --p and p-- must go backwards
 * by 1 byte, crossing word boundaries in reverse.
 */
char g[6];

int test_predec()
{
	char *p;
	p = g;
	p[0] = 10;
	p[1] = 20;
	p[2] = 30;
	p[3] = 40;
	p[4] = 50;

	p = g;
	p = p + 4;
	if (*p-- != 50) return 1;
	if (*p-- != 40) return 2;
	if (*p-- != 30) return 3;
	if (*p-- != 20) return 4;
	if (*p != 10) return 5;
	return 0;
}

int test_postdec()
{
	char *p;
	p = g;
	p[0] = 10;
	p[1] = 20;
	p[2] = 30;

	p = g;
	p = p + 2;
	if (*--p != 20) return 10;
	if (*--p != 10) return 11;
	return 0;
}

main()
{
	int r;
	r = test_predec();
	if (r) return r;
	r = test_postdec();
	if (r) return r;
	return 0;
}
