int
nested(int n)
{
	int i, j, s;

	s = 0;
	for (i = 0; i != n; i++)
		for (j = 0; j != n; j++)
			s++;
	return s;
}

int
main()
{
	return nested(4);
}
