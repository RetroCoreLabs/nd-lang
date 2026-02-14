int
counter()
{
	static int count;
	count = count + 1;
	return count;
}

int
main()
{
	int a;

	a = counter();
	if (a != 1) return 1;

	a = counter();
	if (a != 2) return 2;

	a = counter();
	if (a != 3) return 3;

	a = counter();
	if (a != 4) return 4;

	return 0;
}
