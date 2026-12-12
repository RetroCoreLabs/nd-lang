int
main()
{
	long a;
	long b;

	a = 100000L;
	b = a;

	if (a != 100000L)
		return 1;
	if (b != 100000L)
		return 2;

	a = 200000L;
	if (a != 200000L)
		return 3;

	b = -1L;
	if (b != -1L)
		return 4;

	return 0;
}
