int
main()
{
	long a;
	long b;
	long c;
	a = 1000L;
	b = 1000L;
	c = a * b;
	if (c != 1000000L)
		return 1;
	a = -100L;
	b = 200L;
	c = a * b;
	if (c != -20000L)
		return 2;
	a = 1L;
	c = a * 0L;
	if (c != 0L)
		return 3;
	return 0;
}
