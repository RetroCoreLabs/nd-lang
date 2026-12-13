/*
 * Test 709: Parameter passthrough with spill active.
 * A function receives parameters, stores them in spilled
 * locals, passes them to another function, and verifies
 * the results. Tests that parameter values survive the
 * load-from-stack, store-to-ovf, load-from-ovf cycle.
 *
 * Checks:
 *  1 - passthrough of param a wrong
 *  2 - passthrough of param b wrong
 *  3 - local copy of param wrong
 *  4 - chained passthrough wrong
 * 21 - all pass
 */

int identity(x)
	int x;
{
	return x;
}

int add3(a, b, c)
	int a, b, c;
{
	return a + b + c;
}

int passthru(a, b, c)
	int a;
	int b;
	int c;
{
	int buf[120];
	int r1, r2, r3;

	/* store params in far-zone locals */
	buf[0] = a;
	buf[60] = b;
	buf[119] = c;

	/* pass original params through to other functions */
	r1 = identity(a);
	r2 = identity(b);
	r3 = add3(a, b, c);

	if (r1 != 10) return 1;
	if (r2 != 20) return 2;
	if (buf[0] != 10) return 3;
	if (r3 != 60) return 4;

	return 21;
}

main()
{
	return passthru(10, 20, 30);
}
