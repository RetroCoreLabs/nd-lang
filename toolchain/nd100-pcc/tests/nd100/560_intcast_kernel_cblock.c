int data[40];

int
main()
{
	char *cp1;
	char *cp2;
	int round;
	int b1, b2;
	int aligned1, aligned2;
	int rem1, rem2;

	round = 7;

	cp1 = (char *)data;
	cp2 = (char *)data + 8;
	b1 = (int)cp1;
	b2 = (int)cp2;
	aligned1 = b1 & ~round;
	aligned2 = b2 & ~round;
	if (aligned2 - aligned1 != 8) return 1;

	cp1 = (char *)data;
	cp2 = (char *)data + 1;
	b1 = (int)cp1;
	b2 = (int)cp2;
	rem1 = b1 & round;
	rem2 = b2 & round;
	if (((rem2 - rem1) & round) != 1) return 2;

	cp1 = (char *)data + 2;
	cp2 = (char *)data + 5;
	b1 = (int)cp1;
	b2 = (int)cp2;
	rem1 = b1 & round;
	rem2 = b2 & round;
	if (((rem2 - rem1) & round) != 3) return 3;

	cp1 = (char *)data;
	cp2 = (char *)data + 8;
	if (((int)cp1 & ~round) != ((int)cp2 & ~round) - 8) return 4;

	return 21;
}
