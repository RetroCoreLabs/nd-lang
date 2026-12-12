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
	while (ret_zero()) {
		x = 1;
		break;
	}
	return x;
}
