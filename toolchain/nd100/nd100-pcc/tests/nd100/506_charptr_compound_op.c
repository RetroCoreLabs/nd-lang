int data[3];

int
main()
{
	char *p;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x5A5A;

	p = (char *)data;
	*p = *p | 0x20;
	if (data[0] != 0x6142) return 1;

	p = (char *)data;
	p = p + 1;
	*p = *p | 0x20;
	if (data[0] != 0x6162) return 2;

	p = (char *)data;
	p = p + 2;
	*p = *p & 0x0F;
	if (data[1] != 0x0344) return 3;

	p = (char *)data;
	p = p + 3;
	*p = *p ^ 0xFF;
	if (data[1] != 0x03BB) return 4;

	if (data[2] != 0x5A5A) return 5;

	return 21;
}
