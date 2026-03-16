/* Charptr subtraction: p - q must give byte count.
 * Also: p - N must go backwards by N bytes.
 */
char g[10];

int test_ptrsub()
{
	char *p, *q;
	int diff;

	p = g;
	q = g;
	q = q + 5;
	diff = q - p;
	if (diff != 5) return 1;

	q = q + 3;
	diff = q - p;
	if (diff != 8) return 2;

	diff = p - q;
	if (diff != -8) return 3;
	return 0;
}

int test_ptrsub_const()
{
	char *p, *q;

	p = g;
	p[0] = 10;
	p[7] = 77;

	q = p + 7;
	q = q - 7;
	if (*q != 10) return 10;
	return 0;
}

main()
{
	int r;
	r = test_ptrsub();
	if (r) return r;
	r = test_ptrsub_const();
	if (r) return r;
	return 0;
}
