static int
add(a, b)
	int a;
	int b;
{
	return a + b;
}

static int
mul(a, b)
	int a;
	int b;
{
	return a * b;
}

int
main()
{
	int r;
	r = add(mul(2, 3), mul(4, 5));
	if (r != 26)
		return 1;
	r = add(mul(3, 3), add(mul(2, 2), 1));
	if (r != 14)
		return 2;
	return 0;
}
