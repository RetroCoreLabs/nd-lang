int
hi16(long v)
{
	int *p;
	p = (int *)&v;
	return *p;
}

int
lo16(long v)
{
	int *p;
	p = (int *)&v;
	return *(p + 1);
}

int
main()
{
	long a, b, c;

	a = 100000L;
	b = 200000L;
	c = a + b;
	if (hi16(c) != 4) return 1;
	if (lo16(c) != -27680) return 2;

	c = b - a;
	if (hi16(c) != 1) return 3;
	if (lo16(c) != -31072) return 4;

	a = 0L;
	b = 1L;
	c = a + b;
	if (hi16(c) != 0) return 5;
	if (lo16(c) != 1) return 6;

	a = 32768L;
	b = 32768L;
	c = a + b;
	if (hi16(c) != 1) return 7;
	if (lo16(c) != 0) return 8;

	return 0;
}
