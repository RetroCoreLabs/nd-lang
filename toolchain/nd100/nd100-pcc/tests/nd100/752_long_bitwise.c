/*
 * Test 752: long bitwise AND, OR, XOR, NOT comprehensive
 * Verify both words (MSW and LSW) are affected
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gb, gc;

int
test_and()
{
	ga = -1;
	gb = -1;
	gc = ga & gb;
	if (gc != -1) return 1;

	ga = -1;
	gb = 0;
	gc = ga & gb;
	if (gc != 0) return 2;

	/* 0x00010001 & 0x00010000 = 0x00010000 = 65536 */
	ga = 65537;
	gb = 65536;
	gc = ga & gb;
	if (gc != 65536) return 3;

	/* 0x0000FFFF & 0xFFFF0000 = 0 */
	ga = 65535;
	gb = -65536;
	gc = ga & gb;
	if (gc != 0) return 4;

	/* 0x00FF00FF & 0xFF00FF00: MSW=0x0000, LSW=0x0000 */
	ga = 16711935;
	gb = -16711936;
	gc = ga & gb;
	if (gc != 0) return 5;

	return 0;
}

int
test_or()
{
	ga = 0;
	gb = 0;
	gc = ga | gb;
	if (gc != 0) return 6;

	ga = -1;
	gb = 0;
	gc = ga | gb;
	if (gc != -1) return 7;

	/* 0x0000FFFF | 0xFFFF0000 = 0xFFFFFFFF = -1 */
	ga = 65535;
	gb = -65536;
	gc = ga | gb;
	if (gc != -1) return 8;

	/* 0x00010000 | 0x00000001 = 0x00010001 = 65537 */
	ga = 65536;
	gb = 1;
	gc = ga | gb;
	if (gc != 65537) return 9;

	return 0;
}

int
test_xor()
{
	ga = 0;
	gb = 0;
	gc = ga ^ gb;
	if (gc != 0) return 10;

	ga = -1;
	gb = -1;
	gc = ga ^ gb;
	if (gc != 0) return 11;

	ga = -1;
	gb = 0;
	gc = ga ^ gb;
	if (gc != -1) return 12;

	/* 0x0000FFFF ^ 0xFFFF0000 = 0xFFFFFFFF = -1 */
	ga = 65535;
	gb = -65536;
	gc = ga ^ gb;
	if (gc != -1) return 13;

	/* 0x00010001 ^ 0x00010001 = 0 */
	ga = 65537;
	gb = 65537;
	gc = ga ^ gb;
	if (gc != 0) return 14;

	return 0;
}

int
test_not()
{
	ga = 0;
	gc = ~ga;
	if (gc != -1) return 15;

	ga = -1;
	gc = ~ga;
	if (gc != 0) return 16;

	/* ~0x0000FFFF = 0xFFFF0000 = -65536 */
	ga = 65535;
	gc = ~ga;
	if (gc != -65536) return 17;

	/* ~0x00010000 = 0xFFFEFFFF = -65537 */
	ga = 65536;
	gc = ~ga;
	if (gc != -65537) return 18;

	return 0;
}

int
main()
{
	int r;

	r = test_and();
	if (r != 0) return r;

	r = test_or();
	if (r != 0) return r;

	r = test_xor();
	if (r != 0) return r;

	r = test_not();
	if (r != 0) return r;

	return 42;
}
