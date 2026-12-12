/* Charptr + constant offset: p+N must advance by N bytes.
 * Tests small, medium, and word-boundary-crossing offsets.
 */
char g[20];

int test_add_const()
{
	char *p;
	int i;

	p = g;
	for (i = 0; i < 20; i++)
		p[i] = i + 1;

	p = g;
	if (*(p + 0) != 1) return 1;
	if (*(p + 1) != 2) return 2;
	if (*(p + 2) != 3) return 3;
	if (*(p + 5) != 6) return 4;
	if (*(p + 10) != 11) return 5;
	if (*(p + 19) != 20) return 6;
	return 0;
}

main()
{
	return test_add_const();
}
