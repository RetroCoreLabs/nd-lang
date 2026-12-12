/*
 * Test 745: long addition comprehensive
 * Tests small+small, carry from LSW to MSW, overflow, negative
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_small()
{
	ga = 1;
	gb = 2;
	gc = ga + gb;
	if (gc != 3) return 1;

	ga = 100;
	gb = 200;
	gc = ga + gb;
	if (gc != 300) return 2;

	ga = 0;
	gb = 0;
	gc = ga + gb;
	if (gc != 0) return 3;

	ga = 0;
	gb = 1;
	gc = ga + gb;
	if (gc != 1) return 4;

	return 0;
}

int
test_carry()
{
	/* LSW carry: 65535 + 1 = 65536 (MSW becomes 1, LSW becomes 0) */
	ga = 65535;
	gb = 1;
	gc = ga + gb;
	if (gc != 65536) return 5;

	/* LSW carry: 32768 + 32768 = 65536 */
	ga = 32768;
	gb = 32768;
	gc = ga + gb;
	if (gc != 65536) return 6;

	/* Large values crossing word boundary */
	ga = 60000;
	gb = 10000;
	gc = ga + gb;
	if (gc != 70000) return 7;

	/* Both have MSW set: 65536 + 65536 = 131072 */
	ga = 65536;
	gb = 65536;
	gc = ga + gb;
	if (gc != 131072) return 8;

	return 0;
}

int
test_negative()
{
	ga = -1;
	gb = 1;
	gc = ga + gb;
	if (gc != 0) return 9;

	ga = -100;
	gb = -200;
	gc = ga + gb;
	if (gc != -300) return 10;

	ga = -1;
	gb = -1;
	gc = ga + gb;
	if (gc != -2) return 11;

	ga = 100;
	gb = -50;
	gc = ga + gb;
	if (gc != 50) return 12;

	return 0;
}

int
test_large()
{
	ga = 1000000;
	gb = 1000000;
	gc = ga + gb;
	if (gc != 2000000) return 13;

	ga = 2147483646;
	gb = 1;
	gc = ga + gb;
	if (gc != 2147483647) return 14;

	return 0;
}

int
main()
{
	int r;

	r = test_small();
	if (r != 0) return r;

	r = test_carry();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_large();
	if (r != 0) return r;

	return 42;
}
