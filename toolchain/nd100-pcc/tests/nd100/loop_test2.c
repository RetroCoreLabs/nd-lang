static int
count_up(n)
	int n;
{
	int i, c;
	c = 0;
	for (i = 0; i < n; i++)
		c = c + 1;
	return c;
}

int
main()
{
	if (count_up(5) == 5) {
		return 0;
	}
	return 1;
}
