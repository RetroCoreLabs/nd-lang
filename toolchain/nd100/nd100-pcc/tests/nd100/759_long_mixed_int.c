/*
 * Test 759: long in expressions with int (mixed type arithmetic)
 * Return 42 on success, 1-20 on specific failure
 */

long ga, gc;

int
test_long_plus_int()
{
	int i;

	ga = 65536;
	i = 1;
	gc = ga + i;
	if (gc != 65537) return 1;

	ga = 0;
	i = -1;
	gc = ga + i;
	if (gc != -1) return 2;

	ga = -1;
	i = 1;
	gc = ga + i;
	if (gc != 0) return 3;

	return 0;
}

int
test_long_minus_int()
{
	int i;

	ga = 65536;
	i = 1;
	gc = ga - i;
	if (gc != 65535) return 4;

	ga = 0;
	i = 1;
	gc = ga - i;
	if (gc != -1) return 5;

	ga = 70000;
	i = 5000;
	gc = ga - i;
	if (gc != 65000) return 6;

	return 0;
}

int
test_long_mul_int()
{
	int i;

	ga = 1000;
	i = 100;
	gc = ga * i;
	if (gc != 100000) return 7;

	ga = 256;
	i = 256;
	gc = ga * i;
	if (gc != 65536) return 8;

	ga = -10;
	i = 10;
	gc = ga * i;
	if (gc != -100) return 9;

	return 0;
}

int
test_long_div_int()
{
	int i;

	ga = 100000;
	i = 100;
	gc = ga / i;
	if (gc != 1000) return 10;

	ga = 65536;
	i = 2;
	gc = ga / i;
	if (gc != 32768) return 11;

	return 0;
}

int
test_int_assigned_to_long()
{
	int a, b;
	long result;

	a = 200;
	b = 300;
	result = a + b;
	if (result != 500) return 12;

	a = 32767;
	b = 0;
	result = a;
	if (result != 32767) return 13;

	a = -1;
	result = a;
	if (result != -1) return 14;

	return 0;
}

int
test_comparison_mixed()
{
	int i;

	ga = 65536;
	i = 100;
	if (!(ga > i)) return 15;

	ga = 0;
	i = 0;
	if (!(ga == i)) return 16;

	ga = -1;
	i = -1;
	if (!(ga == i)) return 17;

	ga = 100;
	i = 100;
	if (!(ga == i)) return 18;

	return 0;
}

int
main()
{
	int r;

	r = test_long_plus_int();
	if (r != 0) return r;

	r = test_long_minus_int();
	if (r != 0) return r;

	r = test_long_mul_int();
	if (r != 0) return r;

	r = test_long_div_int();
	if (r != 0) return r;

	r = test_int_assigned_to_long();
	if (r != 0) return r;

	r = test_comparison_mixed();
	if (r != 0) return r;

	return 42;
}
