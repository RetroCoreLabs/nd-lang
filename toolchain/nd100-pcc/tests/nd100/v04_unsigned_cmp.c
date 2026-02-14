int
main()
{
	unsigned int a, b;

	a = 0;
	b = 1;
	if (!(a < b)) return 1;
	if (a >= b) return 2;

	a = 1;
	b = 0;
	if (!(a > b)) return 3;
	if (a <= b) return 4;

	a = 100;
	b = 100;
	if (!(a >= b)) return 5;
	if (!(a <= b)) return 6;
	if (a > b) return 7;
	if (a < b) return 8;

	a = 0xFFFF;
	b = 0x7FFF;
	if (!(a > b)) return 9;
	if (a <= b) return 10;

	a = 0;
	b = 0xFFFF;
	if (!(a < b)) return 11;
	if (a >= b) return 12;

	a = 0xFFFE;
	b = 0xFFFF;
	if (!(a < b)) return 13;

	return 0;
}
