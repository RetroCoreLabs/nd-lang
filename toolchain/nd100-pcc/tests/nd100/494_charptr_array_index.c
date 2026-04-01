int data[3];

int
main()
{
	char *p;
	int i;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x4546;

	p = (char *)data;

	if (p[0] != 0x41) return 1;
	if (p[1] != 0x42) return 2;
	if (p[2] != 0x43) return 3;
	if (p[3] != 0x44) return 4;
	if (p[4] != 0x45) return 5;
	if (p[5] != 0x46) return 6;

	i = 0;
	if (p[i] != 0x41) return 7;
	i = 3;
	if (p[i] != 0x44) return 8;
	i = 5;
	if (p[i] != 0x46) return 9;

	p[0] = 0x61;
	p[3] = 0x64;
	if (data[0] != 0x6142) return 10;
	if (data[1] != 0x4364) return 11;

	i = 1;
	p[i] = 0x62;
	if (data[0] != 0x6162) return 12;

	return 21;
}
