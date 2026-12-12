int counter;

int
bump()
{
	counter = counter + 1;
	return 1;
}

int
zero()
{
	return 0;
}

int
main()
{
	counter = 0;
	if (zero() && bump())
		return 1;
	if (counter != 0)
		return 2;
	counter = 0;
	if (bump() || bump())
		;
	if (counter != 1)
		return 3;
	return 0;
}
