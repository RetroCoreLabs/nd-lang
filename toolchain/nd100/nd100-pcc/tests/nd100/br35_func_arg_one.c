int
ret_arg(x)
int x;
{
	return x;
}

int
main()
{
	if (ret_arg(1))
		return 0;
	return 1;
}
