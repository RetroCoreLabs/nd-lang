/*
 * Test 748: long division comprehensive
 * Tests simple, large/small, negative, divide by 1
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_simple()
{
	ga = 6;
	gb = 2;
	gc = ga / gb;
	if (gc != 3) return 1;

	ga = 100;
	gb = 10;
	gc = ga / gb;
	if (gc != 10) return 2;

	ga = 10000;
	gb = 100;
	gc = ga / gb;
	if (gc != 100) return 3;

	return 0;
}

int
test_large()
{
	ga = 1000000;
	gb = 1000;
	gc = ga / gb;
	if (gc != 1000) return 4;

	ga = 65536;
	gb = 256;
	gc = ga / gb;
	if (gc != 256) return 5;

	ga = 131072;
	gb = 2;
	gc = ga / gb;
	if (gc != 65536) return 6;

	return 0;
}

int
test_negative()
{
	ga = -100;
	gb = 10;
	gc = ga / gb;
	if (gc != -10) return 7;

	ga = 100;
	gb = -10;
	gc = ga / gb;
	if (gc != -10) return 8;

	ga = -100;
	gb = -10;
	gc = ga / gb;
	if (gc != 10) return 9;

	ga = -1;
	gb = 1;
	gc = ga / gb;
	if (gc != -1) return 10;

	return 0;
}

int
test_div_by_one()
{
	ga = 0;
	gb = 1;
	gc = ga / gb;
	if (gc != 0) return 11;

	ga = 1;
	gb = 1;
	gc = ga / gb;
	if (gc != 1) return 12;

	ga = 65536;
	gb = 1;
	gc = ga / gb;
	if (gc != 65536) return 13;

	ga = 1000000;
	gb = 1;
	gc = ga / gb;
	if (gc != 1000000) return 14;

	return 0;
}

int
test_truncation()
{
	/* Integer division truncates toward zero */
	ga = 7;
	gb = 2;
	gc = ga / gb;
	if (gc != 3) return 15;

	ga = 1;
	gb = 2;
	gc = ga / gb;
	if (gc != 0) return 16;

	/* NOTE: 65535/65536 triggers __ldiv bug, tested separately */

	return 0;
}

int
main()
{
	int r;

	r = test_simple();
	if (r != 0) return r;

	r = test_large();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_div_by_one();
	if (r != 0) return r;

	r = test_truncation();
	if (r != 0) return r;

	return 42;
}
