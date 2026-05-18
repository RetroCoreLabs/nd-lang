/*
 * Test 754: long to int conversion (truncation)
 * Tests truncation, high bits lost
 * Return 42 on success, 1-20 on specific failure
 */

long ga;

int
test_small_values()
{
	int i;

	ga = 0;
	i = ga;
	if (i != 0) return 1;

	ga = 1;
	i = ga;
	if (i != 1) return 2;

	ga = 100;
	i = ga;
	if (i != 100) return 3;

	ga = 32767;
	i = ga;
	if (i != 32767) return 4;

	return 0;
}

int
test_negative()
{
	int i;

	ga = -1;
	i = ga;
	if (i != -1) return 5;

	ga = -100;
	i = ga;
	if (i != -100) return 6;

	ga = -32768;
	i = ga;
	if (i != -32768) return 7;

	return 0;
}

int
test_truncation()
{
	int i;

	/* 65536 = 0x00010000: LSW=0, truncation gives 0 */
	ga = 65536;
	i = ga;
	if (i != 0) return 8;

	/* 65537 = 0x00010001: LSW=1, truncation gives 1 */
	ga = 65537;
	i = ga;
	if (i != 1) return 9;

	/* 65535 = 0x0000FFFF: LSW=0xFFFF, truncation gives -1 (signed) */
	ga = 65535;
	i = ga;
	if (i != -1) return 10;

	/* 131071 = 0x0001FFFF: LSW=0xFFFF, truncation gives -1 */
	ga = 131071;
	i = ga;
	if (i != -1) return 11;

	/* 70000 = 0x00011170: LSW=0x1170=4464 */
	ga = 70000;
	i = ga;
	if (i != 4464) return 12;

	return 0;
}

int
test_unsigned_trunc()
{
	unsigned int u;

	ga = 65536;
	u = ga;
	if (u != 0) return 13;

	ga = 65537;
	u = ga;
	if (u != 1) return 14;

	ga = 65535;
	u = ga;
	if (u != 65535) return 15;

	return 0;
}

int
main()
{
	int r;

	r = test_small_values();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_truncation();
	if (r != 0) return r;

	r = test_unsigned_trunc();
	if (r != 0) return r;

	return 42;
}
