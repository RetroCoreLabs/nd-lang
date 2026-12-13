/*
 * Test 741: long greater-or-equal (>=) comprehensive
 * Tests same MSW, different MSW, negative, zero, equal case, boundary
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb;

int
test_greater()
{
	ga = 300;
	gb = 200;
	if (!(ga >= gb)) return 1;

	ga = 70000;
	gb = 60000;
	if (!(ga >= gb)) return 2;

	ga = 1;
	gb = -1;
	if (!(ga >= gb)) return 3;

	ga = -100;
	gb = -200;
	if (!(ga >= gb)) return 4;

	return 0;
}

int
test_equal()
{
	ga = 0;
	gb = 0;
	if (!(ga >= gb)) return 5;

	ga = 200;
	gb = 200;
	if (!(ga >= gb)) return 6;

	ga = 70000;
	gb = 70000;
	if (!(ga >= gb)) return 7;

	ga = -1;
	gb = -1;
	if (!(ga >= gb)) return 8;

	ga = 2147483647;
	gb = 2147483647;
	if (!(ga >= gb)) return 9;

	return 0;
}

int
test_less()
{
	ga = 200;
	gb = 300;
	if (ga >= gb) return 10;

	ga = 60000;
	gb = 70000;
	if (ga >= gb) return 11;

	ga = -1;
	gb = 1;
	if (ga >= gb) return 12;

	ga = -200;
	gb = -100;
	if (ga >= gb) return 13;

	return 0;
}

int
test_boundary()
{
	ga = 65536;
	gb = 65535;
	if (!(ga >= gb)) return 14;

	ga = 65535;
	gb = 65536;
	if (ga >= gb) return 15;

	ga = 65536;
	gb = 65536;
	if (!(ga >= gb)) return 16;

	ga = -2147483647;
	gb = -2147483647;
	if (!(ga >= gb)) return 17;

	return 0;
}

int
main()
{
	int r;

	r = test_greater();
	if (r != 0) return r;

	r = test_equal();
	if (r != 0) return r;

	r = test_less();
	if (r != 0) return r;

	r = test_boundary();
	if (r != 0) return r;

	return 42;
}
