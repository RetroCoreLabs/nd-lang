int
ret_zero()
{
	return 0;
}

int
ret_one()
{
	return 1;
}

int
main()
{
	if (ret_zero() || ret_one())
		return 0;
	return 1;
}
