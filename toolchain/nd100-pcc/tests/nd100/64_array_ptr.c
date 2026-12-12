int
first(int *p)
{
	return *p;
}

int
main()
{
	int a[3];

	a[0] = 42;
	a[1] = 43;
	a[2] = 44;
	return first(a);
}
