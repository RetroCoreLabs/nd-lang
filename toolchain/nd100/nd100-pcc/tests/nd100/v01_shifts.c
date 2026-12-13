int
main()
{
	int a;

	a = 1 << 0;
	if (a \!= 1) return 1;

	a = 1 << 1;
	if (a \!= 2) return 2;

	a = 1 << 4;
	if (a \!= 16) return 3;

	a = 1 << 8;
	if (a \!= 256) return 4;

	a = 256 >> 1;
	if (a \!= 128) return 5;

	a = 256 >> 4;
	if (a \!= 16) return 6;

	a = 256 >> 8;
	if (a \!= 1) return 7;

	a = -1 >> 1;
	if (a \!= -1) return 8;

	a = -256 >> 4;
	if (a \!= -16) return 9;

	a = 0;
	a = a << 5;
	if (a \!= 0) return 10;

	return 0;
}
