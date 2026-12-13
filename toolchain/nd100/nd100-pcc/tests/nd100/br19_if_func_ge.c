int
ret_zero()
{
	return 0;
}

int
main()
{
	if (ret_zero() >= 0)
		return 0;
	return 1;
}
