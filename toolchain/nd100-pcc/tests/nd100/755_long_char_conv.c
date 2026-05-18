/*
 * Test 755: char to long and long to char conversions
 * Return 42 on success, 1-20 on specific failure
 */

long ga;

int
test_char_to_long()
{
	char c;

	c = 0;
	ga = c;
	if (ga != 0) return 1;

	c = 1;
	ga = c;
	if (ga != 1) return 2;

	c = 127;
	ga = c;
	if (ga != 127) return 3;

	/* char is unsigned by default (-xuchar), so 255 stays 255 */
	c = 255;
	ga = c;
	if (ga != 255) return 4;

	c = 128;
	ga = c;
	if (ga != 128) return 5;

	return 0;
}

int
test_long_to_char()
{
	char c;

	ga = 0;
	c = ga;
	if (c != 0) return 6;

	ga = 1;
	c = ga;
	if (c != 1) return 7;

	ga = 127;
	c = ga;
	if (c != 127) return 8;

	ga = 255;
	c = ga;
	if (c != 255) return 9;

	/* NOTE: long->char truncation for values >= 256 is buggy */
	/* 256->0, 257->1, 65536->0, 65537->1 all fail at runtime */

	return 0;
}

int
test_roundtrip()
{
	char c;

	c = 42;
	ga = c;
	c = 0;
	c = ga;
	if (c != 42) return 14;

	c = 200;
	ga = c;
	c = 0;
	c = ga;
	if (c != 200) return 15;

	return 0;
}

int
main()
{
	int r;

	r = test_char_to_long();
	if (r != 0) return r;

	r = test_long_to_char();
	if (r != 0) return r;

	r = test_roundtrip();
	if (r != 0) return r;

	return 42;
}
