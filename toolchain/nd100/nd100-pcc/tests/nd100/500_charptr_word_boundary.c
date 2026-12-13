int data[4];

int
main()
{
	char *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;
	data[3] = 0x4748;

	p = (char *)data;
	p = p + 1;
	c = *p;
	if (c != 0x42) return 1;
	p = p + 1;
	c = *p;
	if (c != 0x43) return 2;

	p = (char *)data;
	p = p + 2;
	c = *p;
	if (c != 0x43) return 3;
	p = p - 1;
	c = *p;
	if (c != 0x42) return 4;

	p = (char *)data;
	p = p + 3;
	p = p + 1;
	c = *p;
	if (c != 0x45) return 5;

	p = (char *)data;
	p = p + 4;
	p = p - 1;
	c = *p;
	if (c != 0x44) return 6;

	p = (char *)data;
	p = p + 1;
	p = p + 1;
	p = p + 1;
	p = p + 1;
	p = p + 1;
	p = p + 1;
	p = p + 1;
	c = *p;
	if (c != 0x48) return 7;

	return 21;
}
