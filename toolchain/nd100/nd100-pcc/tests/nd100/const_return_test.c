static int
return_const()
{
	return 42;
}

int
main()
{
	if (return_const() == 42) {
		return 0;
	}
	return 1;
}
