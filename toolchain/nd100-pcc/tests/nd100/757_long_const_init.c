/*
 * Test 757: long constant initialization and assignment
 * Tests 0, 1, -1, 65535, 65536, 0x7FFFFFFF, -2147483648
 * Return 42 on success, 1-20 on specific failure
 */

long g0, g1, gn1, gffff, g10000, gmax, gmin;

int
test_global_init()
{
	g0 = 0;
	if (g0 != 0) return 1;

	g1 = 1;
	if (g1 != 1) return 2;

	gn1 = -1;
	if (gn1 != -1) return 3;

	gffff = 65535;
	if (gffff != 65535) return 4;

	g10000 = 65536;
	if (g10000 != 65536) return 5;

	gmax = 2147483647;
	if (gmax != 2147483647) return 6;

	gmin = -2147483648;
	if (gmin != -2147483648) return 7;

	return 0;
}

int
test_local_init()
{
	long l0, l1, ln1, lffff, l10000, lmax, lmin;

	l0 = 0;
	if (l0 != 0) return 8;

	l1 = 1;
	if (l1 != 1) return 9;

	ln1 = -1;
	if (ln1 != -1) return 10;

	lffff = 65535;
	if (lffff != 65535) return 11;

	l10000 = 65536;
	if (l10000 != 65536) return 12;

	lmax = 2147483647;
	if (lmax != 2147483647) return 13;

	lmin = -2147483648;
	if (lmin != -2147483648) return 14;

	return 0;
}

int
test_other_constants()
{
	long la;

	la = 32767;
	if (la != 32767) return 15;

	la = -32768;
	if (la != -32768) return 16;

	la = 100000;
	if (la != 100000) return 17;

	la = -100000;
	if (la != -100000) return 18;

	la = 1000000;
	if (la != 1000000) return 19;

	return 0;
}

int
main()
{
	int r;

	r = test_global_init();
	if (r != 0) return r;

	r = test_local_init();
	if (r != 0) return r;

	r = test_other_constants();
	if (r != 0) return r;

	return 42;
}
