int
counted_copy(d, s, n)
char *d;
char *s;
int n;
{
	while (n > 0) {
		*d++ = *s++;
		n = n - 1;
	}
	return 0;
}

int src[2];
int dst[2];
int canary[1];

int
main()
{
	char *sp, *dp;

	canary[0] = 0x5A5A;
	src[0] = 0x4142;
	src[1] = 0x4344;
	dst[0] = 0;
	dst[1] = 0;

	sp = (char *)src;
	dp = (char *)dst;
	counted_copy(dp, sp, 3);

	if (dst[0] != 0x4142) return 1;
	if (dst[1] != 0x4300) return 2;

	dst[0] = 0;
	dst[1] = 0;
	sp = (char *)src;
	dp = (char *)dst;
	counted_copy(dp, sp, 1);

	if (dst[0] != 0x4100) return 3;
	if (dst[1] != 0) return 4;
	if (canary[0] != 0x5A5A) return 5;

	return 21;
}
