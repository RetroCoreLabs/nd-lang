int (*gfn)(int, int);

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
	gfn = add;
	r = gfn(10, 20);
	if (r != 30)
		return 1;
	gfn = mul;
	r = gfn(5, 6);
	if (r != 30)
		return 2;
	return 0;
}
