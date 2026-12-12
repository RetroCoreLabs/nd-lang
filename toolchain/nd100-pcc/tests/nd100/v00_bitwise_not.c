int
main()
{
	int a;

	a = ~0;
	if (a != -1) return 1;

	a = ~1;
	if (a != -2) return 2;

	a = ~(-1);
	if (a != 0) return 3;

	a = ~0x7F;
	if (a + 128 != 0) return 4;

	a = 0x5555;
	a = ~a;
	if (a + 21846 != 0) return 5;

	return 0;
}
