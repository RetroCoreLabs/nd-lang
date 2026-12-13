int
main()
{
	long a, b;

	/* Test > with positive values */
	a = 100L;
	b = 50L;
	if (!(a > b))
		return 1;

	/* Test > with equal values - should be false */
	a = 75L;
	b = 75L;
	if (a > b)
		return 2;

	/* Test > false case */
	a = 25L;
	b = 50L;
	if (a > b)
		return 3;

	/* Test > with negative values */
	a = -5L;
	b = -15L;
	if (!(a > b))
		return 4;

	return 0;
}
