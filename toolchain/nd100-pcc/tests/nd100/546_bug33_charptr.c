char buf[8];

int
main()
{
	char *p, *q;

	buf[0] = 'A';
	buf[1] = 'B';
	buf[2] = 'C';
	buf[3] = 'D';

	p = &buf[0];
	q = &buf[4];

	p = p + 4;
	q = q + 4;

	*--q = *--p;
	*--q = *--p;
	*--q = *--p;
	*--q = *--p;

	if (buf[4] != 'A') return 1;
	if (buf[5] != 'B') return 2;
	if (buf[6] != 'C') return 3;
	if (buf[7] != 'D') return 4;

	return 21;
}
