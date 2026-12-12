int data[20];

int
main()
{
	char *p;
	int a0, am1, am3;

	p = (char *)data + 10;

	a0 = (int)p;
	am1 = (int)(p - 1);
	am3 = (int)(p - 3);

	if (a0 - am1 != 1) return 1;
	if (a0 - am3 != 3) return 2;
	if (am1 - am3 != 2) return 3;

	return 21;
}
