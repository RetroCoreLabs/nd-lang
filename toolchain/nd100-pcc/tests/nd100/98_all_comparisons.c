int
test_eq(int a, int b)
{
	return a == b;
}

int
test_ne(int a, int b)
{
	return a != b;
}

int
test_lt(int a, int b)
{
	if (a < b)
		return 1;
	return 0;
}

int
test_gt(int a, int b)
{
	if (a > b)
		return 1;
	return 0;
}

int
test_le(int a, int b)
{
	if (a <= b)
		return 1;
	return 0;
}

int
test_ge(int a, int b)
{
	if (a >= b)
		return 1;
	return 0;
}

int
main()
{
	int r;

	r = test_eq(5, 5);
	r += test_ne(3, 4);
	r += test_lt(2, 3);
	r += test_gt(5, 2);
	r += test_le(3, 3);
	r += test_ge(4, 4);
	return r;
}
