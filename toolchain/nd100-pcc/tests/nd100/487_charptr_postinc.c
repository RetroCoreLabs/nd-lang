int data[3];

int
main()
{
	char *p, c;

	data[0] = 0x4142;
	data[1] = 0x4344;
	data[2] = 0x5A5A;

	p = (char *)data;
	c = *p++;
	if (c != 0x41) return 1;
	c = *p++;
	if (c != 0x42) return 2;
	c = *p++;
	if (c != 0x43) return 3;
	c = *p++;
	if (c != 0x44) return 4;

	data[0] = 0;
	data[1] = 0;
	p = (char *)data;
	*p++ = 0x61;
	*p++ = 0x62;
	*p++ = 0x63;
	*p++ = 0x64;

	if (data[0] != 0x6162) return 5;
	if (data[1] != 0x6364) return 6;
	if (data[2] != 0x5A5A) return 7;

	return 21;
}
