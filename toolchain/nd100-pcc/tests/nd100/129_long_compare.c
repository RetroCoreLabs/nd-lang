int
main()
{
	long a;
	long b;
	a = 100000L;
	b = 200000L;
	if (!(a < b))
		return 1;
	if (!(a <= b))
		return 2;
	if (b < a)
		return 3;
	if (a == b)
		return 4;
	if (!(a != b))
		return 5;
	if (!(b > a))
		return 6;
	if (!(b >= a))
		return 7;
	a = -1L;
	b = 0L;
	if (!(a < b))
		return 8;
	if (a > b)
		return 9;
	a = -1L;
	b = -1L;
	if (a != b)
		return 10;
	if (!(a == b))
		return 11;
	return 0;
}
