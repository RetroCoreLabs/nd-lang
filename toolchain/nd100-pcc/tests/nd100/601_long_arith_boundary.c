int
main()
{
	long a, b, c;

	a = 32767L;
	b = 1L;
	c = a + b;
	if (c != 32768L) return 1;

	a = 65535L;
	b = 1L;
	c = a + b;
	if (c != 65536L) return 2;

	a = 100000L;
	b = 200000L;
	c = a + b;
	if (c != 300000L) return 3;

	a = 1000000L;
	b = 999999L;
	c = a - b;
	if (c != 1L) return 4;

	a = -1L;
	b = 1L;
	c = a + b;
	if (c != 0L) return 5;

	a = 0L;
	b = -1L;
	c = a + b;
	if (c != -1L) return 6;

	return 21;
}
