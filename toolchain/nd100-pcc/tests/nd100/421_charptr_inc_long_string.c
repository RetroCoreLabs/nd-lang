/* Charptr increment over long strings (many word boundaries).
 * Tests *s++ in a loop that iterates > 100 times.
 * Validates that byte offset normalization works across
 * many word boundaries without the MIN skip hazard.
 */
char longstr[128];

int test_fill_and_walk()
{
	char *p;
	int i, sum;

	p = longstr;
	for (i = 0; i < 128; i++)
		*p++ = (i & 127) + 1;

	p = longstr;
	sum = 0;
	for (i = 0; i < 128; i++)
		sum = sum + *p++;

	if (sum != 8256) return 1;
	return 0;
}

int test_strlen_long()
{
	char *p;
	int n;

	p = longstr;
	p[0] = 65;
	p[99] = 66;
	p[100] = 0;

	p = longstr;
	n = 0;
	while (*p) {
		n = n + 1;
		p = p + 1;
	}
	if (n != 100) return 2;
	return 0;
}

main()
{
	int r;
	r = test_fill_and_walk();
	if (r) return r;
	r = test_strlen_long();
	if (r) return r;
	return 0;
}
