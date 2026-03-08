int
main()
{
	long a, b;

	/* Test < with positive values */
	a = 50L;
	b = 100L;
	if (!(a < b))
		return 1;

	/* Test < with equal values - should be false */
	a = 75L;
	b = 75L;
	if (a < b)
		return 2;

	/* Test < false case */
	a = 100L;
	b = 50L;
	if (a < b)
		return 3;

	/* Test < with negative values */
	a = -50L;
	b = -25L;
	if (!(a < b))
		return 4;

	return 0;
}
