int data[3];

int
main()
{
	char *p1, *p2, c1, c2;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	p1 = (char *)data;
	p2 = (char *)data;

	c1 = *p1++;
	c2 = *p2;
	p2 = p2 + 1;
	if (c1 != c2) return 1;
	if (c1 != 0x41) return 2;

	c1 = *p1++;
	c2 = *p2;
	p2 = p2 + 1;
	if (c1 != c2) return 3;
	if (c1 != 0x42) return 4;

	p1 = (char *)data;
	p2 = (char *)data;

	c1 = *++p1;
	p2 = p2 + 1;
	c2 = *p2;
	if (c1 != c2) return 5;
	if (c1 != 0x42) return 6;

	c1 = *++p1;
	p2 = p2 + 1;
	c2 = *p2;
	if (c1 != c2) return 7;
	if (c1 != 0x43) return 8;

	p1 = (char *)data;
	p1 = p1 + 5;
	p2 = (char *)data;
	p2 = p2 + 5;

	c1 = *p1--;
	c2 = *p2;
	p2 = p2 - 1;
	if (c1 != c2) return 9;
	if (c1 != 0x46) return 10;

	p1 = (char *)data;
	p1 = p1 + 5;
	p2 = (char *)data;
	p2 = p2 + 5;

	c1 = *--p1;
	p2 = p2 - 1;
	c2 = *p2;
	if (c1 != c2) return 11;
	if (c1 != 0x45) return 12;

	return 21;
}
