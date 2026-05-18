/*
 * Test 740: long less-than (<) comprehensive
 * Tests same MSW, different MSW, negative, zero, boundary values
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb;

int
test_same_msw()
{
	ga = 200;
	gb = 300;
	if (!(ga < gb)) return 1;

	ga = 300;
	gb = 200;
	if (ga < gb) return 2;

	ga = 200;
	gb = 200;
	if (ga < gb) return 3;

	return 0;
}

int
test_diff_msw()
{
	ga = 60000;
	gb = 70000;
	if (!(ga < gb)) return 4;

	ga = 70000;
	gb = 60000;
	if (ga < gb) return 5;

	ga = 65535;
	gb = 65536;
	if (!(ga < gb)) return 6;

	return 0;
}

int
test_negative()
{
	ga = -2;
	gb = -1;
	if (!(ga < gb)) return 7;

	ga = -1;
	gb = -2;
	if (ga < gb) return 8;

	ga = -1;
	gb = 1;
	if (!(ga < gb)) return 9;

	ga = 1;
	gb = -1;
	if (ga < gb) return 10;

	ga = -200;
	gb = -100;
	if (!(ga < gb)) return 11;

	return 0;
}

int
test_zero()
{
	ga = 0;
	gb = 0;
	if (ga < gb) return 12;

	ga = 0;
	gb = 1;
	if (!(ga < gb)) return 13;

	ga = 1;
	gb = 0;
	if (ga < gb) return 14;

	ga = -1;
	gb = 0;
	if (!(ga < gb)) return 15;

	return 0;
}

int
test_boundary()
{
	ga = 65535;
	gb = 65536;
	if (!(ga < gb)) return 16;

	ga = 32766;
	gb = 32767;
	if (!(ga < gb)) return 17;

	ga = 2147483646;
	gb = 2147483647;
	if (!(ga < gb)) return 18;

	ga = -2147483647;
	gb = -2147483647;
	if (ga < gb) return 19;

	return 0;
}

int
main()
{
	int r;

	r = test_same_msw();
	if (r != 0) return r;

	r = test_diff_msw();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_zero();
	if (r != 0) return r;

	r = test_boundary();
	if (r != 0) return r;

	return 42;
}
