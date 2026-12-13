int
main()
{
	int s;
	s = 0;
	if (s != 0)
		return 1;
	s = 10;
	if (s != 10)
		return 2;
	s = 20;
	if (s != 20)
		return 3;
	if (20 - 10 != 10)
		return 4;
	return 0;
}
