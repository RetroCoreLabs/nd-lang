int data[10];

int
main()
{
	char *base;
	int b0, b1, b2, b3;

	base = (char *)data;

	b0 = (int)&base[0];
	b1 = (int)&base[1];
	b2 = (int)&base[2];
	b3 = (int)&base[3];

	if (b1 - b0 != 1) return 1;
	if (b2 - b0 != 2) return 2;
	if (b3 - b0 != 3) return 3;
	if (b3 - b1 != 2) return 4;

	return 21;
}
