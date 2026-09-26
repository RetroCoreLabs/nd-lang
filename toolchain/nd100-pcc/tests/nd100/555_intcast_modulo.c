int data[10];

int
main()
{
	char *p;
	int m0, m1, m2, m3, m4, m5;

	p = (char *)data;

	m0 = (int)(p + 0) % 4;
	m1 = (int)(p + 1) % 4;
	m2 = (int)(p + 2) % 4;
	m3 = (int)(p + 3) % 4;
	m4 = (int)(p + 4) % 4;
	m5 = (int)(p + 5) % 4;

	if (((m1 - m0) & 3) != 1) return 1;
	if (((m2 - m0) & 3) != 2) return 2;
	if (((m3 - m0) & 3) != 3) return 3;
	if (m4 != m0) return 4;
	if (((m5 - m0) & 3) != 1) return 5;

	return 21;
}
