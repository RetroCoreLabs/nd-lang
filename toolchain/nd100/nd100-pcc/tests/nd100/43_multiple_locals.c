int
many_locals()
{
	int a, b, c, d, e, f;

	a = 1;
	b = 2;
	c = 3;
	d = 4;
	e = 5;
	f = 6;
	return a + b + c + d + e + f;
}

int
main()
{
	return many_locals();
}
