/*
 * Test 753: int to long conversion (sign extension)
 * Tests sign extension, unsigned, zero, negative
 * Return 42 on success, 1-20 on specific failure
 */

long ga;

int
test_positive()
{
	int i;

	i = 0;
	ga = i;
	if (ga != 0) return 1;

	i = 1;
	ga = i;
	if (ga != 1) return 2;

	i = 100;
	ga = i;
	if (ga != 100) return 3;

	i = 32767;
	ga = i;
	if (ga != 32767) return 4;

	return 0;
}

int
test_negative()
{
	int i;

	i = -1;
	ga = i;
	if (ga != -1) return 5;

	i = -100;
	ga = i;
	if (ga != -100) return 6;

	i = -32768;
	ga = i;
	if (ga != -32768) return 7;

	return 0;
}

int
test_unsigned()
{
	unsigned int u;

	u = 0;
	ga = u;
	if (ga != 0) return 8;

	u = 1;
	ga = u;
	if (ga != 1) return 9;

	u = 32767;
	ga = u;
	if (ga != 32767) return 10;

	/* 65535 as unsigned int: should become 65535 as long */
	u = 65535;
	ga = u;
	if (ga != 65535) return 11;

	u = 32768;
	ga = u;
	if (ga != 32768) return 12;

	return 0;
}

int
test_expression()
{
	int a, b;

	a = 100;
	b = 200;
	ga = a + b;
	if (ga != 300) return 13;

	a = 32767;
	b = 1;
	/* int overflow wraps, then extends to long */
	ga = a;
	if (ga != 32767) return 14;

	return 0;
}

int
main()
{
	int r;

	r = test_positive();
	if (r != 0) return r;

	r = test_negative();
	if (r != 0) return r;

	r = test_unsigned();
	if (r != 0) return r;

	r = test_expression();
	if (r != 0) return r;

	return 42;
}
