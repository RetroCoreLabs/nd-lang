int
backward_copy(s, d, n)
char *s;
char *d;
int n;
{
	s = s + n;
	d = d + n;
	while (n > 0) {
		*--d = *--s;
		n = n - 1;
	}
	return 0;
}

int src[3];
int dst[3];
int canary[1];

int
main()
{
	char *sp, *dp;

	canary[0] = 0x5A5A;
	src[0] = 0x4142;
	src[1] = 0x4344;
	src[2] = 0x4500;
	dst[0] = 0;
	dst[1] = 0;
	dst[2] = 0;

	sp = (char *)src;
	dp = (char *)dst;
	backward_copy(sp, dp, 5);

	if (dst[0] != 0x4142) return 1;
	if (dst[1] != 0x4344) return 2;
	if (dst[2] != 0x4500) return 3;
	if (canary[0] != 0x5A5A) return 4;

	return 21;
}
