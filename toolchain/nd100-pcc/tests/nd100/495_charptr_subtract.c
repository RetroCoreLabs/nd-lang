int data[4];

int
main()
{
	char *base, *p;
	int diff;

	data[0] = 0x4142;
	data[1] = 0x4344;

	base = (char *)data;

	p = base;
	diff = p - base;
	if (diff != 0) return 1;

	p = base + 1;
	diff = p - base;
	if (diff != 1) return 2;

	p = base + 2;
	diff = p - base;
	if (diff != 2) return 3;

	p = base + 7;
	diff = p - base;
	if (diff != 7) return 4;

	diff = base - p;
	if (diff != -7) return 5;

	p = base + 3;
	diff = p - base;
	if (diff != 3) return 6;

	return 21;
}
