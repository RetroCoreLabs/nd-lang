int data[10];

int
main()
{
	char *p;
	int a0, a1, a5, a8;

	p = (char *)data;

	a0 = (int)(p + 0);
	a1 = (int)(p + 1);
	a5 = (int)(p + 5);
	a8 = (int)(p + 8);

	if (a1 - a0 != 1) return 1;
	if (a5 - a0 != 5) return 2;
	if (a8 - a0 != 8) return 3;
	if (a8 - a5 != 3) return 4;
	if (a5 - a1 != 4) return 5;

	return 21;
}
