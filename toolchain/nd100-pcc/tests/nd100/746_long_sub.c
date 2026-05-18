/*
 * Test 746: long subtraction comprehensive
 * Tests borrow, underflow, negative result
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_basic()
{
	ga = 3;
	gb = 2;
	gc = ga - gb;
	if (gc != 1) return 1;

	ga = 300;
	gb = 100;
	gc = ga - gb;
	if (gc != 200) return 2;

	ga = 1;
	gb = 1;
	gc = ga - gb;
	if (gc != 0) return 3;

	ga = 0;
	gb = 0;
	gc = ga - gb;
	if (gc != 0) return 4;

	return 0;
}

int
test_borrow()
{
	/* Borrow from MSW: 65536 - 1 = 65535 */
	ga = 65536;
	gb = 1;
	gc = ga - gb;
	if (gc != 65535) return 5;

	/* 131072 - 65536 = 65536 */
	ga = 131072;
	gb = 65536;
	gc = ga - gb;
	if (gc != 65536) return 6;

	/* 70000 - 10000 = 60000 */
	ga = 70000;
	gb = 10000;
	gc = ga - gb;
	if (gc != 60000) return 7;

	return 0;
}

int
test_negative_result()
{
	ga = 0;
	gb = 1;
	gc = ga - gb;
	if (gc != -1) return 8;

	ga = 100;
	gb = 200;
	gc = ga - gb;
	if (gc != -100) return 9;

	ga = -100;
	gb = 100;
	gc = ga - gb;
	if (gc != -200) return 10;

	return 0;
}

int
test_negative_ops()
{
	ga = -100;
	gb = -200;
	gc = ga - gb;
	if (gc != 100) return 11;

	ga = -1;
	gb = -1;
	gc = ga - gb;
	if (gc != 0) return 12;

	ga = -200;
	gb = -100;
	gc = ga - gb;
	if (gc != -100) return 13;

	return 0;
}

int
test_large()
{
	ga = 2147483647;
	gb = 1;
	gc = ga - gb;
	if (gc != 2147483646) return 14;

	ga = 2000000;
	gb = 1000000;
	gc = ga - gb;
	if (gc != 1000000) return 15;

	return 0;
}

int
main()
{
	int r;

	r = test_basic();
	if (r != 0) return r;

	r = test_borrow();
	if (r != 0) return r;

	r = test_negative_result();
	if (r != 0) return r;

	r = test_negative_ops();
	if (r != 0) return r;

	r = test_large();
	if (r != 0) return r;

	return 42;
}
