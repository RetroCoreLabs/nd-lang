int
find_mismatch(a, b, n)
char *a;
char *b;
int n;
{
	int pos;

	pos = 0;
	while (n > 0) {
		if (*a != *b)
			return pos;
		a = a + 1;
		b = b + 1;
		n = n - 1;
		pos = pos + 1;
	}
	return -1;
}

int buf1[2];
int buf2[2];

int
main()
{
	char *p1, *p2;
	int r;

	buf1[0] = 0x4142;
	buf1[1] = 0x4344;
	buf2[0] = 0x4142;
	buf2[1] = 0x4344;

	p1 = (char *)buf1;
	p2 = (char *)buf2;
	r = find_mismatch(p1, p2, 4);
	if (r != -1) return 1;

	buf2[1] = 0x4345;
	p1 = (char *)buf1;
	p2 = (char *)buf2;
	r = find_mismatch(p1, p2, 4);
	if (r != 3) return 2;

	buf2[0] = 0x5142;
	p1 = (char *)buf1;
	p2 = (char *)buf2;
	r = find_mismatch(p1, p2, 4);
	if (r != 0) return 3;

	return 21;
}
