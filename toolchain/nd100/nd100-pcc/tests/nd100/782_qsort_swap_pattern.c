char data[8];

qswap(a1, a2, n)
	char *a1, *a2;
	int n;
{
	register char c, *i, *j;
	i = a1;
	j = a2;
	do {
		c = *i;
		*i++ = *j;
		*j++ = c;
	} while (--n);
}

main()
{
	data[0] = 'A';
	data[1] = 'B';
	data[2] = 'C';
	data[3] = 'X';
	data[4] = 'Y';
	data[5] = 'Z';
	qswap(data, data + 3, 3);
	if (data[0] != 'X') return 1;
	if (data[1] != 'Y') return 2;
	if (data[2] != 'Z') return 3;
	if (data[3] != 'A') return 4;
	if (data[4] != 'B') return 5;
	if (data[5] != 'C') return 6;
	return 21;
}
