int
main()
{
	int a, b;

	a = 10 / 3;
	if (a != 3) return 1;

	a = 10 % 3;
	if (a != 1) return 2;

	a = 100 / 10;
	if (a != 10) return 3;

	a = 100 % 10;
	if (a != 0) return 4;

	a = -10 / 3;
	if (a != -3) return 5;

	a = -10 % 3;
	if (a != -1) return 6;

	a = 7 / 1;
	if (a != 7) return 7;

	a = 7 % 1;
	if (a != 0) return 8;

	a = 0 / 5;
	if (a != 0) return 9;

	a = 0 % 5;
	if (a != 0) return 10;

	a = 32767 / 2;
	if (a != 16383) return 11;

	b = 1000;
	a = b / 10;
	if (a != 100) return 12;

	return 0;
}
