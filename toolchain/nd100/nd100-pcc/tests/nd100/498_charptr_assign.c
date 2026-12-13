int data[2];

int
main()
{
	char *p, *q;
	int *ip;

	data[0] = 0x4142;
	data[1] = 0x4344;

	ip = data;
	p = (char *)ip;
	if (*p != 0x41) return 1;

	q = p;
	q = q + 3;
	if (*q != 0x44) return 2;

	p = q;
	if (*p != 0x44) return 3;

	p = 0;
	q = p;
	if (q != 0) return 4;

	ip = data;
	ip = ip + 1;
	p = (char *)ip;
	if (*p != 0x43) return 5;

	return 21;
}
