/*
 * Test 728: Very large frame, NNN=500.
 * 487 locals + 8 + 5 = 500 words. Extreme far-zone usage.
 *
 * Checks:
 *  1 - near zone local wrong
 *  2 - mid far zone wrong
 *  3 - deep far zone wrong
 *  4 - very deep far zone wrong
 *  5 - loop in large frame wrong
 * 55 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_huge()
{
	int a[120];
	int b[120];
	int c[120];
	int d[120];
	int e[7];
	/* 487 words + 8 + 5 = 500 */
	int i, sum;

	a[0] = 10;
	a[119] = 20;
	b[60] = 30;
	c[100] = 40;
	d[119] = 50;

	nop(0);

	if (a[0] != 10) return 1;
	if (b[60] != 30) return 2;
	if (c[100] != 40) return 3;
	if (d[119] != 50) return 4;

	/* loop touching various positions */
	sum = 0;
	i = 0;
	while (i < 5) {
		e[i] = i + 1;
		sum = sum + e[i];
		i = i + 1;
	}
	if (sum != 15) return 5;

	return 55;
}

int main()
{
	return test_huge();
}
