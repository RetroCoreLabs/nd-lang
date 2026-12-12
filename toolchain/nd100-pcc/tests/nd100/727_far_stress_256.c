/*
 * Test 727: Stress test with NNN=256 (large frame).
 * 243 locals + 8 + 5 = 256 words. Many far-zone locals.
 *
 * Checks:
 *  1 - first local wrong
 *  2 - local at offset 100 wrong
 *  3 - local at offset 200 wrong
 *  4 - last local wrong
 *  5 - cross-zone arithmetic wrong
 * 54 - all pass
 */

int sink;
int nop(x) int x; { sink = x; return x; }

int test_stress()
{
	int a[60];
	int b[60];
	int c[60];
	int d[60];
	int e[3];
	/* 243 locals + 8 + 5 = 256, large frame */

	a[0] = 1;
	a[59] = 2;
	b[30] = 3;
	c[50] = 4;
	d[59] = 5;
	e[2] = 6;

	nop(0);

	if (a[0] != 1) return 1;
	if (b[30] != 3) return 2;
	if (d[59] != 5) return 3;
	if (e[2] != 6) return 4;
	if (a[0] + b[30] + d[59] + e[2] != 15) return 5;

	return 54;
}

int main()
{
	return test_stress();
}
