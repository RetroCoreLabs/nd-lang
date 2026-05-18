/*
 * Test 756: unsigned long comparisons and arithmetic
 * Return 42 on success, 1-20 on specific failure
 */

unsigned long ua, ub, uc;

int
test_unsigned_compare()
{
	/* All bits set is max positive for unsigned */
	ua = 4294967295;
	ub = 0;
	if (!(ua > ub)) return 1;

	ua = 0;
	ub = 4294967295;
	if (!(ua < ub)) return 2;

	ua = 2147483648;
	ub = 2147483647;
	if (!(ua > ub)) return 3;

	ua = 2147483648;
	ub = 2147483648;
	if (!(ua == ub)) return 4;

	ua = 2147483648;
	ub = 2147483648;
	if (ua != ub) return 5;

	return 0;
}

int
test_unsigned_add()
{
	ua = 2147483647;
	ub = 1;
	uc = ua + ub;
	if (uc != 2147483648) return 6;

	ua = 4294967294;
	ub = 1;
	uc = ua + ub;
	if (uc != 4294967295) return 7;

	return 0;
}

int
test_unsigned_sub()
{
	ua = 4294967295;
	ub = 1;
	uc = ua - ub;
	if (uc != 4294967294) return 8;

	ua = 2147483648;
	ub = 1;
	uc = ua - ub;
	if (uc != 2147483647) return 9;

	return 0;
}

int
test_unsigned_mul()
{
	ua = 65536;
	ub = 2;
	uc = ua * ub;
	if (uc != 131072) return 10;

	ua = 1000;
	ub = 1000;
	uc = ua * ub;
	if (uc != 1000000) return 11;

	return 0;
}

/* NOTE: unsigned long div/mod omitted - no _uldiv/_ulmod runtime helpers */

int
main()
{
	int r;

	r = test_unsigned_compare();
	if (r != 0) return r;

	r = test_unsigned_add();
	if (r != 0) return r;

	r = test_unsigned_sub();
	if (r != 0) return r;

	r = test_unsigned_mul();
	if (r != 0) return r;

	return 42;
}
