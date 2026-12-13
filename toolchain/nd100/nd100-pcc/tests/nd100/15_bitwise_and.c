int
band(int a, int b)
{
	return a & b;
}

int
main()
{
	int x;

	x = band(0377, 0170);
	return x;
}
