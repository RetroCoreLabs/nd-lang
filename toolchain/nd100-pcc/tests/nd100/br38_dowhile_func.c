int
ret_zero()
{
	return 0;
}

int
main()
{
	int x;
	x = 0;
	do {
		x = x + 1;
	} while (ret_zero());
	if (x == 1)
		return 0;
	return 1;
}
