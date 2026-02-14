int
test_and(int a, int b)
{
	if (a && b)
		return 1;
	return 0;
}

int
test_or(int a, int b)
{
	if (a || b)
		return 1;
	return 0;
}

int
main()
{
	int x;

	x = test_and(1, 1);
	x += test_or(0, 1);
	return x;
}
