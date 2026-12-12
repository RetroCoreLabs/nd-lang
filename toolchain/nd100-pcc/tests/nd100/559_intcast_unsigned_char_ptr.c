int data[10];

int
main()
{
	unsigned char *p;
	int a0, a1, a3;

	p = (unsigned char *)data;

	a0 = (int)(p + 0);
	a1 = (int)(p + 1);
	a3 = (int)(p + 3);

	if (a1 - a0 != 1) return 1;
	if (a3 - a0 != 3) return 2;
	if (a3 - a1 != 2) return 3;

	return 21;
}
