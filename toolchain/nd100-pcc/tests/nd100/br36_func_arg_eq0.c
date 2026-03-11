int
ret_arg(x)
int x;
{
	return x;
}

int
main()
{
	if (ret_arg(0) == 0)
		return 0;
	return 1;
}
