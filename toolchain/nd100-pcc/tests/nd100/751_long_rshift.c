/*
 * Test 751: long right shift comprehensive
 * Tests arithmetic (signed) and logical (unsigned long) right shift
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gc;
unsigned long ua, uc;

int
test_signed_basic()
{
	ga = 2;
	gc = ga >> 1;
	if (gc != 1) return 1;

	ga = 256;
	gc = ga >> 8;
	if (gc != 1) return 2;

	ga = 65536;
	gc = ga >> 16;
	if (gc != 1) return 3;

	ga = 100;
	gc = ga >> 0;
	if (gc != 100) return 4;

	return 0;
}

int
test_signed_negative()
{
	/* Arithmetic right shift preserves sign */
	ga = -2;
	gc = ga >> 1;
	if (gc != -1) return 5;

	ga = -256;
	gc = ga >> 8;
	if (gc != -1) return 6;

	ga = -1;
	gc = ga >> 1;
	if (gc != -1) return 7;

	ga = -1;
	gc = ga >> 16;
	if (gc != -1) return 8;

	return 0;
}

int
test_signed_large()
{
	ga = 131072;
	gc = ga >> 1;
	if (gc != 65536) return 9;

	ga = 131072;
	gc = ga >> 17;
	if (gc != 1) return 10;

	ga = 2147483647;
	gc = ga >> 1;
	if (gc != 1073741823) return 11;

	return 0;
}

int
test_unsigned_basic()
{
	ua = 2;
	uc = ua >> 1;
	if (uc != 1) return 12;

	ua = 256;
	uc = ua >> 8;
	if (uc != 1) return 13;

	ua = 65536;
	uc = ua >> 16;
	if (uc != 1) return 14;

	return 0;
}

int
main()
{
	int r;

	r = test_signed_basic();
	if (r != 0) return r;

	r = test_signed_negative();
	if (r != 0) return r;

	r = test_signed_large();
	if (r != 0) return r;

	r = test_unsigned_basic();
	if (r != 0) return r;

	return 42;
}
