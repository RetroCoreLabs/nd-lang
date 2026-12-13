int
ret_one()
{
	return 1;
}

int
ret_42()
{
	return 42;
}

int
main()
{
	if (ret_one()) {
		if (ret_42())
			return 0;
		return 1;
	}
	return 2;
}
