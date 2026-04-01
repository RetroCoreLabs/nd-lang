int data[3];

int
main()
{
	char *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;

	p = (char *)data;
	c = *++p;
	if (c != 0x42) return 1;
	c = *++p;
	if (c != 0x43) return 2;
	c = *++p;
	if (c != 0x44) return 3;

	data[0] = 0;
	data[1] = 0;
	data[2] = 0x5A5A;
	p = (char *)data;
	*++p = 0x71;
	*++p = 0x72;
	*++p = 0x73;

	if (data[0] != 0x0071) return 4;
	if (data[1] != 0x7273) return 5;
	if (data[2] != 0x5A5A) return 6;

	return 21;
}
