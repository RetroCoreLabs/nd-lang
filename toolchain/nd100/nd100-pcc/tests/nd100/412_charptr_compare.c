/* Charptr comparison: <, >, <=, >=, ==, !=
 * Two char pointers into the same array.
 */
char g[10];

int test_compare()
{
	char *p, *q;

	p = g;
	q = g;
	q = q + 5;

	if (!(p < q)) return 1;
	if (!(p <= q)) return 2;
	if (p > q) return 3;
	if (p >= q) return 4;
	if (p == q) return 5;
	if (!(p != q)) return 6;

	q = p;
	if (p != q) return 7;
	if (!(p == q)) return 8;
	if (!(p <= q)) return 9;
	if (!(p >= q)) return 10;

	return 0;
}

main()
{
	return test_compare();
}
