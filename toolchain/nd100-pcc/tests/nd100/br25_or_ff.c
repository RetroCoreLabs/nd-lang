int
ret_zero()
{
	return 0;
}

int
main()
{
	if (ret_zero() || ret_zero())
		return 1;
	return 0;
}
