int
deref(int *p)
{
	return *p;
}

int
main()
{
	int x;

	x = 99;
	return deref(&x);
}
