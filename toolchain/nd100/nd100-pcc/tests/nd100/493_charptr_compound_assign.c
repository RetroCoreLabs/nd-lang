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
	p += 3;
	c = *p;
	if (c != 0x44) return 1;

	p += 2;
	c = *p;
	if (c != 0x46) return 2;

	p -= 1;
	c = *p;
	if (c != 0x45) return 3;

	p -= 4;
	c = *p;
	if (c != 0x41) return 4;

	p += 7;
	c = *p;
	if (c != 0x48) return 5;

	return 21;
}
