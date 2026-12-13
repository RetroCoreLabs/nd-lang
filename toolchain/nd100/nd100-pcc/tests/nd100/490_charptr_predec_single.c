int data[3];

int
main()
{
	char *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;

	p = (char *)data;
	p = p + 4;
	c = *--p;
	if (c != 0x44) return 1;
	c = *--p;
	if (c != 0x43) return 2;
	c = *--p;
	if (c != 0x42) return 3;
	c = *--p;
	if (c != 0x41) return 4;

	data[0] = 0;
	data[1] = 0;
	data[2] = 0x5A5A;
	p = (char *)data;
	p = p + 4;
	*--p = 0x74;
	*--p = 0x73;
	*--p = 0x72;
	*--p = 0x71;

	if (data[0] != 0x7172) return 5;
	if (data[1] != 0x7374) return 6;
	if (data[2] != 0x5A5A) return 7;

	return 21;
}
