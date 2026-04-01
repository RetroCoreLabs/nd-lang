int
copy_with_count(d, s, n)
char *d;
char *s;
int n;
{
	int total;

	total = 0;
	while (n > 0) {
		*d = *s;
		total = total + *s;
		d = d + 1;
		s = s + 1;
		n = n - 1;
	}
	return total;
}

int src[2];
int dst[2];

int
main()
{
	char *sp, *dp;
	int r;

	src[0] = 0x0102;
	src[1] = 0x0304;
	dst[0] = 0;
	dst[1] = 0;

	sp = (char *)src;
	dp = (char *)dst;
	r = copy_with_count(dp, sp, 4);

	if (dst[0] != 0x0102) return 1;
	if (dst[1] != 0x0304) return 2;
	if (r != 1 + 2 + 3 + 4) return 3;

	return 21;
}
