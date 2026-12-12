int data[10];

int
main()
{
	char *p;
	long l;
	int sum;

	p = (char *)data;
	l = 100000L;

	sum = (int)l + (int)p - (int)p;
	if (sum != (int)100000L) return 1;

	l = l + 1L;
	if (l != 100001L) return 2;

	if ((int)p == 0) return 3;

	return 21;
}
