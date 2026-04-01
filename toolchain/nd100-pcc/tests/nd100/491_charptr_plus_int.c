int data[52];

int
main()
{
	char *base, *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[50] = 0x5152;

	base = (char *)data;

	p = base + 0;
	c = *p;
	if (c != 0x41) return 1;

	p = base + 1;
	c = *p;
	if (c != 0x42) return 2;

	p = base + 2;
	c = *p;
	if (c != 0x43) return 3;

	p = base + 3;
	c = *p;
	if (c != 0x44) return 4;

	p = base + 100;
	c = *p;
	if (c != 0x51) return 5;

	p = base + 101;
	c = *p;
	if (c != 0x52) return 6;

	return 21;
}
