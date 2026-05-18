/*
 * Test 749: long modulo comprehensive
 * Tests positive, negative, power of 2, mod 1
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_basic()
{
	ga = 7;
	gb = 3;
	gc = ga % gb;
	if (gc != 1) return 1;

	ga = 10;
	gb = 3;
	gc = ga % gb;
	if (gc != 1) return 2;

	ga = 100;
	gb = 7;
	gc = ga % gb;
	if (gc != 2) return 3;

	ga = 6;
	gb = 3;
	gc = ga % gb;
	if (gc != 0) return 4;

	return 0;
}

int
test_power_of_2()
{
	ga = 255;
	gb = 256;
	gc = ga % gb;
	if (gc != 255) return 5;

	ga = 256;
	gb = 256;
	gc = ga % gb;
	if (gc != 0) return 6;

	ga = 65537;
	gb = 65536;
	gc = ga % gb;
	if (gc != 1) return 7;

	return 0;
}

int
test_mod_one()
{
	ga = 0;
	gb = 1;
	gc = ga % gb;
	if (gc != 0) return 8;

	ga = 1;
	gb = 1;
	gc = ga % gb;
	if (gc != 0) return 9;

	ga = 1000000;
	gb = 1;
	gc = ga % gb;
	if (gc != 0) return 10;

	return 0;
}

int
test_negative()
{
	/* C behavior: remainder has sign of dividend */
	ga = -7;
	gb = 3;
	gc = ga % gb;
	if (gc != -1) return 11;

	ga = 7;
	gb = -3;
	gc = ga % gb;
	if (gc != 1) return 12;

	ga = -7;
	gb = -3;
	gc = ga % gb;
	if (gc != -1) return 13;

	return 0;
}

int
test_large()
{
	ga = 1000000;
	gb = 1000;
	gc = ga % gb;
	if (gc != 0) return 14;

	ga = 1000001;
	gb = 1000;
	gc = ga % gb;
	if (gc != 1) return 15;

	ga = 65536;
	gb = 10;
	gc = ga % gb;
	if (gc != 6) return 16;

	return 0;
}

int
main()
{
	int r;

	r = test_basic();
	if (r != 0) return r;

	r = test_power_of_2();
	if (r != 0) return r;

	r = test_mod_one();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_large();
	if (r != 0) return r;

	return 42;
}
