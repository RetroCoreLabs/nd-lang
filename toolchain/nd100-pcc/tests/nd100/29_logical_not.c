int
lnot(int a)
{
	return !a;
}

int
main()
{
	int x;

	x = lnot(0);
	x += lnot(42);
	return x;
}
