int
counter()
{
	static int n;

	n = n + 1;
	return n;
}

int
main()
{
	counter();
	counter();
	return counter();
}
