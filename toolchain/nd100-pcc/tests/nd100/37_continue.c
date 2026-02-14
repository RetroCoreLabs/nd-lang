int
sum_odd(int n)
{
	int i, s;

	s = 0;
	for (i = 0; i != n; i++) {
		if ((i & 1) == 0)
			continue;
		s += i;
	}
	return s;
}

int
main()
{
	return sum_odd(10);
}
