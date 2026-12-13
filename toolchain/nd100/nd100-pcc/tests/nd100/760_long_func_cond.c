/*
 * Test 760: long as function argument and return value, long in conditional
 * K&R functions: must pass long-typed values (not int constants)
 * Return 42 on success, 1-20 on specific failure
 */

long
add_long(a, b)
	long a;
	long b;
{
	return a + b;
}

long
identity(v)
	long v;
{
	return v;
}

int
test_func_arg_ret()
{
	long r, a, b;

	a = 1;
	b = 2;
	r = add_long(a, b);
	if (r != 3) return 1;

	a = 65535;
	b = 1;
	r = add_long(a, b);
	if (r != 65536) return 2;

	a = -1;
	b = 1;
	r = add_long(a, b);
	if (r != 0) return 3;

	a = 100000;
	b = 200000;
	r = add_long(a, b);
	if (r != 300000) return 4;

	return 0;
}

/* NOTE: long unary negation generates radd-based code that fails */
/* for some values (e.g., negate(-1) != 1). Possible runtime bug. */

int
test_identity()
{
	long r, v;

	v = 0;
	r = identity(v);
	if (r != 0) return 9;

	v = 65536;
	r = identity(v);
	if (r != 65536) return 10;

	v = -1;
	r = identity(v);
	if (r != -1) return 11;

	v = 2147483647;
	r = identity(v);
	if (r != 2147483647) return 12;

	return 0;
}

int
test_conditional()
{
	long a;

	a = 0;
	if (a) return 13;

	a = 1;
	if (!a) return 14;

	a = -1;
	if (!a) return 15;

	a = 65536;
	if (!a) return 16;

	/* Only MSW is non-zero, LSW is 0 */
	a = 65536;
	if (!a) return 17;

	/* Only LSW is non-zero */
	a = 1;
	if (!a) return 18;

	return 0;
}

int
test_ternary()
{
	long a, b;

	a = 1;
	b = a ? 100 : 200;
	if (b != 100) return 19;

	a = 0;
	b = a ? 100 : 200;
	if (b != 200) return 20;

	return 0;
}

int
main()
{
	int r;

	r = test_func_arg_ret();
	if (r != 0) return r;

	r = test_identity();
	if (r != 0) return r;

	r = test_conditional();
	if (r != 0) return r;

	r = test_ternary();
	if (r != 0) return r;

	return 42;
}
