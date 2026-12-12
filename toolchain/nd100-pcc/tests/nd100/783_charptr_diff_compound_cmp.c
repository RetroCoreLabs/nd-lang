char buf[8];

test(base, max)
	char *base, *max;
{
	char *i, *j, *mid;
	unsigned int lo, hi;

	mid = base + 3;
	j = mid;
	i = mid + 1;

	if ((lo = j - base) <= (hi = max - i))
		return 100 + lo;
	else
		return 200 + hi;
}

main()
{
	int r;
	r = test(buf, buf + 6);
	if (r != 202) return 1;
	return 21;
}
