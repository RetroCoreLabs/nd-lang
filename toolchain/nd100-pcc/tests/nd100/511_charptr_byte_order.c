int data[3];

int
main()
{
	char *p, c;

	data[0] = 0;
	data[1] = 0;
	data[2] = 0x5A5A;

	p = (char *)data;
	*p = 0x41;
	p = p + 1;
	*p = 0x42;
	p = p + 1;
	*p = 0x43;
	p = p + 1;
	*p = 0x44;

	if (data[0] != 0x4142) return 1;
	if (data[1] != 0x4344) return 2;

	p = (char *)data;
	p = p + 3;
	c = *p;
	if (c != 0x44) return 3;
	p = p - 1;
	c = *p;
	if (c != 0x43) return 4;
	p = p - 1;
	c = *p;
	if (c != 0x42) return 5;
	p = p - 1;
	c = *p;
	if (c != 0x41) return 6;

	if (data[2] != 0x5A5A) return 7;

	return 21;
}
