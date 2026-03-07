int
main()
{
	int i;
	int sum;
	sum = 0;
	i = 0;
	for (; i < 5; i++)
		sum = sum + i;
	if (sum != 10)
		return 1;
	sum = 0;
	i = 0;
	for (;;) {
		if (i >= 5)
			break;
		sum = sum + i;
		i = i + 1;
	}
	if (sum != 10)
		return 2;
	sum = 0;
	for (i = 0; i < 5;) {
		sum = sum + i;
		i = i + 1;
	}
	if (sum != 10)
		return 3;
	return 0;
}
