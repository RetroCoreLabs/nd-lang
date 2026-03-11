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
	if (ret_one() || ret_zero())
		return 0;
	return 1;
}
