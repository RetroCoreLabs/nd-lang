int
is_null(int *p)
{
	if (p == 0)
		return 1;
	return 0;
}

int
main()
{
	return is_null(0);
}
