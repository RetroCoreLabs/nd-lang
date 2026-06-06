char buf1[4];
char buf2[4];

swap(a, b, n)
	char *a, *b;
	int n;
{
	register char c;
	while (n > 0) {
		c = *a;
		*a = *b;
		*b = c;
		a = a + 1;
		b = b + 1;
		n = n - 1;
	}
}

main()
{
	buf1[0] = 'A';
	buf1[1] = 'B';
	buf2[0] = 'X';
	buf2[1] = 'Y';
	swap(buf1, buf2, 2);
	if (buf1[0] != 'X') return 1;
	if (buf1[1] != 'Y') return 2;
	if (buf2[0] != 'A') return 3;
	if (buf2[1] != 'B') return 4;
	return 21;
}
