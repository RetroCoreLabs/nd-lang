int
sum_for(int n)
{
	int i, s;

	s = 0;
	for (i = 1; i != n + 1; i++)
		s += i;
	return s;
}

int
main()
{
	return sum_for(5);
}
