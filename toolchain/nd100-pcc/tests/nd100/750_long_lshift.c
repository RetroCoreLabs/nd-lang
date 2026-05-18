/*
 * Test 750: long left shift comprehensive
 * Tests shift by 0,1,8,15,16,17,31, shift into MSW
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gc;

int
test_shift_zero()
{
	ga = 1;
	gc = ga << 0;
	if (gc != 1) return 1;

	ga = 65536;
	gc = ga << 0;
	if (gc != 65536) return 2;

	return 0;
}

int
test_shift_small()
{
	ga = 1;
	gc = ga << 1;
	if (gc != 2) return 3;

	ga = 1;
	gc = ga << 8;
	if (gc != 256) return 4;

	ga = 1;
	gc = ga << 15;
	if (gc != 32768) return 5;

	ga = 100;
	gc = ga << 1;
	if (gc != 200) return 6;

	return 0;
}

int
test_shift_word()
{
	/* Shift by 16: LSW moves entirely to MSW */
	ga = 1;
	gc = ga << 16;
	if (gc != 65536) return 7;

	ga = 255;
	gc = ga << 16;
	if (gc != 16711680) return 8;

	return 0;
}

int
test_shift_cross_word()
{
	/* Shift by 17: bit crosses from LSW to MSW */
	ga = 1;
	gc = ga << 17;
	if (gc != 131072) return 9;

	/* Shift by 8: 256 << 8 = 65536 (carries into MSW) */
	ga = 256;
	gc = ga << 8;
	if (gc != 65536) return 10;

	/* 1 << 31: becomes min negative long (sign bit only) */
	ga = 1;
	gc = ga << 31;
	if (gc != -2147483648) return 11;

	return 0;
}

int
test_shift_values()
{
	/* 0xFF << 8 = 0xFF00 */
	ga = 255;
	gc = ga << 8;
	if (gc != 65280) return 12;

	/* 0x100 << 8 = 0x10000 (into MSW) */
	ga = 256;
	gc = ga << 8;
	if (gc != 65536) return 13;

	/* 3 << 16 = 196608 (0x30000) */
	ga = 3;
	gc = ga << 16;
	if (gc != 196608) return 14;

	return 0;
}

int
main()
{
	int r;

	r = test_shift_zero();
	if (r != 0) return r;

	r = test_shift_small();
	if (r != 0) return r;

	r = test_shift_word();
	if (r != 0) return r;

	r = test_shift_cross_word();
	if (r != 0) return r;

	r = test_shift_values();
	if (r != 0) return r;

	return 42;
}
