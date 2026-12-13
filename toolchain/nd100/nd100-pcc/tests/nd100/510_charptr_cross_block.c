int data[3];

int
main()
{
	char *p, c;
	int cond;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	p = (char *)data;
	cond = 1;
	if (cond)
		p = p + 2;
	c = *p;
	if (c != 0x43) return 1;

	p = (char *)data;
	cond = 0;
	if (cond)
		p = p + 2;
	c = *p;
	if (c != 0x41) return 2;

	p = (char *)data;
	cond = 1;
	if (cond)
		p = p + 1;
	else
		p = p + 3;
	c = *p;
	if (c != 0x42) return 3;

	p = (char *)data;
	cond = 0;
	if (cond)
		p = p + 1;
	else
		p = p + 3;
	c = *p;
	if (c != 0x44) return 4;

	p = (char *)data;
	c = cond ? *(p + 1) : *(p + 3);
	if (c != 0x44) return 5;

	return 21;
}
