int
main()
{
	int a, n;

	a = 1;
	n = 4;
	a = a << n;
	if (a != 16) return 1;

	a = 256;
	n = 4;
	a = a >> n;
	if (a != 16) return 2;

	a = 1;
	n = 0;
	a = a << n;
	if (a != 1) return 3;

	a = 0xFF;
	n = 8;
	a = a << n;
	if (a + 256 != 0) return 4;

	a = 1024;
	n = 10;
	a = a >> n;
	if (a != 1) return 5;

	return 0;
}
