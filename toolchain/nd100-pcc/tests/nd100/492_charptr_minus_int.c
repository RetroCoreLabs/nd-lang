int data[4];

int
main()
{
	char *base, *end, *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;
	data[3] = 0x4748;

	base = (char *)data;
	end = base + 8;

	p = end - 1;
	c = *p;
	if (c != 0x48) return 1;

	p = end - 2;
	c = *p;
	if (c != 0x47) return 2;

	p = end - 5;
	c = *p;
	if (c != 0x44) return 3;

	p = end - 8;
	c = *p;
	if (c != 0x41) return 4;

	return 21;
}
