/* Charptr word boundary crossing.
 * Byte 0 = high byte of word 0, byte 1 = low byte of word 0,
 * byte 2 = high byte of word 1, etc.
 * Tests sequential write then read across multiple words.
 */
char g[16];

int test_boundary()
{
	char *p;
	int i;

	p = g;
	for (i = 0; i < 16; i++)
		p[i] = i + 1;

	/* Verify each byte across 8 words */
	p = g;
	for (i = 0; i < 16; i++) {
		if (p[i] != i + 1)
			return i + 1;
	}
	return 0;
}

int test_walk()
{
	char *p;
	int sum;

	p = g;
	p[0] = 10;
	p[1] = 20;
	p[2] = 30;
	p[3] = 40;

	sum = 0;
	p = g;
	sum = sum + *p; p = p + 1;
	sum = sum + *p; p = p + 1;
	sum = sum + *p; p = p + 1;
	sum = sum + *p;

	if (sum != 100) return 20;
	return 0;
}

main()
{
	int r;
	r = test_boundary();
	if (r) return r;
	r = test_walk();
	if (r) return r;
	return 0;
}
