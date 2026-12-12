int
main()
{
	long a;
	int b;
	long c;
	a = 100000L;
	b = 200;
	c = a + b;
	if (c != 100200L)
		return 1;
	c = a - b;
	if (c != 99800L)
		return 2;
	b = -5;
	c = a + b;
	if (c != 99995L)
		return 3;
	return 0;
}
