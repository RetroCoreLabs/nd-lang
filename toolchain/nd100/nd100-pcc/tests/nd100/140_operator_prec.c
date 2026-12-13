int
main()
{
	int a;
	a = 1 + 2 << 2;
	if (a != 12)
		return 1;
	a = 10 - 3 - 2;
	if (a != 5)
		return 2;
	a = 8 / 4 / 2;
	if (a != 1)
		return 3;
	a = 5 & 3 == 1;
	if (a != 0)
		return 4;
	a = (5 & 3) == 1;
	if (a != 1)
		return 5;
	return 0;
}
