int data[10];

int
main()
{
	char *p;
	int s0, s1, s2;

	p = (char *)data;

	s0 = (int)(p + 0) >> 1;
	s1 = (int)(p + 2) >> 1;
	s2 = (int)(p + 4) >> 1;

	if (s1 - s0 != 1) return 1;
	if (s2 - s0 != 2) return 2;
	if (s2 - s1 != 1) return 3;

	return 21;
}
