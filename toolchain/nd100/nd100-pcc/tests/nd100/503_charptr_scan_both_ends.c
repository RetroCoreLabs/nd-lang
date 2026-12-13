int
first_mismatch(s, len)
char *s;
int len;
{
	char *lo, *hi;
	int pos;

	lo = s;
	hi = s + len - 1;
	pos = 0;
	while (lo < hi) {
		if (*lo != *hi)
			return pos;
		lo = lo + 1;
		hi = hi - 1;
		pos = pos + 1;
	}
	return -1;
}

int buf[3];

int
main()
{
	char *p;
	int r;

	buf[0] = 0x4142;
	buf[1] = 0x4241;
	p = (char *)buf;
	r = first_mismatch(p, 4);
	if (r != -1) return 1;

	buf[0] = 0x4142;
	buf[1] = 0x4341;
	p = (char *)buf;
	r = first_mismatch(p, 4);
	if (r != 1) return 2;

	buf[0] = 0x4142;
	buf[1] = 0x4243;
	p = (char *)buf;
	r = first_mismatch(p, 4);
	if (r != 0) return 3;

	return 21;
}
