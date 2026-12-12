int
is_palindrome(s, len)
char *s;
int len;
{
	char *lo, *hi;

	lo = s;
	hi = s + len;
	while (lo < hi) {
		hi = hi - 1;
		if (*lo != *hi)
			return 0;
		lo = lo + 1;
	}
	return 1;
}

int buf1[2];
int buf2[2];

int
main()
{
	char *p;

	buf1[0] = 0x4142;
	buf1[1] = 0x4241;
	p = (char *)buf1;
	if (!is_palindrome(p, 4)) return 1;

	buf2[0] = 0x4142;
	buf2[1] = 0x4344;
	p = (char *)buf2;
	if (is_palindrome(p, 4)) return 2;

	buf1[0] = 0x4100;
	p = (char *)buf1;
	if (!is_palindrome(p, 1)) return 3;

	buf1[0] = 0x4142;
	buf1[1] = 0x4100;
	p = (char *)buf1;
	if (!is_palindrome(p, 3)) return 4;

	return 21;
}
