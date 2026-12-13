/*
 * Test 747: long multiplication comprehensive
 * Tests small*small, result > 16-bit, negative*negative, zero
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_small()
{
	ga = 2;
	gb = 3;
	gc = ga * gb;
	if (gc != 6) return 1;

	ga = 10;
	gb = 10;
	gc = ga * gb;
	if (gc != 100) return 2;

	ga = 100;
	gb = 100;
	gc = ga * gb;
	if (gc != 10000) return 3;

	return 0;
}

int
test_large_result()
{
	/* Result > 16 bits: 256 * 256 = 65536 */
	ga = 256;
	gb = 256;
	gc = ga * gb;
	if (gc != 65536) return 4;

	/* 1000 * 1000 = 1000000 */
	ga = 1000;
	gb = 1000;
	gc = ga * gb;
	if (gc != 1000000) return 5;

	/* 300 * 300 = 90000 */
	ga = 300;
	gb = 300;
	gc = ga * gb;
	if (gc != 90000) return 6;

	return 0;
}

int
test_negative()
{
	ga = -1;
	gb = 1;
	gc = ga * gb;
	if (gc != -1) return 7;

	ga = -1;
	gb = -1;
	gc = ga * gb;
	if (gc != 1) return 8;

	ga = -10;
	gb = 10;
	gc = ga * gb;
	if (gc != -100) return 9;

	ga = -10;
	gb = -10;
	gc = ga * gb;
	if (gc != 100) return 10;

	ga = -100;
	gb = 100;
	gc = ga * gb;
	if (gc != -10000) return 11;

	return 0;
}

int
test_zero()
{
	ga = 0;
	gb = 1000000;
	gc = ga * gb;
	if (gc != 0) return 12;

	ga = 1000000;
	gb = 0;
	gc = ga * gb;
	if (gc != 0) return 13;

	ga = 0;
	gb = 0;
	gc = ga * gb;
	if (gc != 0) return 14;

	return 0;
}

int
test_one()
{
	ga = 1;
	gb = 65536;
	gc = ga * gb;
	if (gc != 65536) return 15;

	ga = 65536;
	gb = 1;
	gc = ga * gb;
	if (gc != 65536) return 16;

	return 0;
}

int
main()
{
	int r;

	r = test_small();
	if (r != 0) return r;

	r = test_large_result();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_zero();
	if (r != 0) return r;

	r = test_one();
	if (r != 0) return r;

	return 42;
}
