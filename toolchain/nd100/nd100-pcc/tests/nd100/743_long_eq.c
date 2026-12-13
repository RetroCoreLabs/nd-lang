/*
 * Test 743: long equal (==) comprehensive
 * Tests equal, not-equal, MSW-only-diff, LSW-only-diff
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb;

int
test_equal()
{
	ga = 0;
	gb = 0;
	if (!(ga == gb)) return 1;

	ga = 1;
	gb = 1;
	if (!(ga == gb)) return 2;

	ga = -1;
	gb = -1;
	if (!(ga == gb)) return 3;

	ga = 65535;
	gb = 65535;
	if (!(ga == gb)) return 4;

	ga = 65536;
	gb = 65536;
	if (!(ga == gb)) return 5;

	ga = 2147483647;
	gb = 2147483647;
	if (!(ga == gb)) return 6;

	ga = 70000;
	gb = 70000;
	if (!(ga == gb)) return 7;

	return 0;
}

int
test_not_equal()
{
	ga = 0;
	gb = 1;
	if (ga == gb) return 8;

	ga = 1;
	gb = 0;
	if (ga == gb) return 9;

	ga = -1;
	gb = 1;
	if (ga == gb) return 10;

	ga = 100;
	gb = 200;
	if (ga == gb) return 11;

	return 0;
}

int
test_msw_only_diff()
{
	/* Same LSW (0), different MSW */
	ga = 0;
	gb = 65536;
	if (ga == gb) return 12;

	ga = 65536;
	gb = 131072;
	if (ga == gb) return 13;

	/* Both have LSW=0 but opposite sign in MSW */
	ga = 65536;
	gb = -65536;
	if (ga == gb) return 14;

	return 0;
}

int
test_lsw_only_diff()
{
	/* Same MSW (1), different LSW */
	ga = 65536;
	gb = 65537;
	if (ga == gb) return 15;

	ga = 65537;
	gb = 65536;
	if (ga == gb) return 16;

	/* Same MSW (0), different LSW */
	ga = 100;
	gb = 200;
	if (ga == gb) return 17;

	return 0;
}

int
main()
{
	int r;

	r = test_equal();
	if (r != 0) return r;

	r = test_not_equal();
	if (r != 0) return r;

	r = test_msw_only_diff();
	if (r != 0) return r;

	r = test_lsw_only_diff();
	if (r != 0) return r;

	return 42;
}
