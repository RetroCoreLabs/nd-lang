int
forward_copy(s, d, n)
char *s;
char *d;
int n;
{
	while (n > 0) {
		*d++ = *s++;
		n = n - 1;
	}
	return 0;
}

int src[4];
int dst[4];
int canary[1];

int
main()
{
	char *sp, *dp;

	canary[0] = 0x5A5A;
	src[0] = 0x4142;
	src[1] = 0x4344;
	src[2] = 0x4546;
	src[3] = 0x4748;
	dst[0] = 0;
	dst[1] = 0;
	dst[2] = 0;
	dst[3] = 0;

	sp = (char *)src;
	dp = (char *)dst;
	forward_copy(sp, dp, 8);

	if (dst[0] != 0x4142) return 1;
	if (dst[1] != 0x4344) return 2;
	if (dst[2] != 0x4546) return 3;
	if (dst[3] != 0x4748) return 4;
	if (canary[0] != 0x5A5A) return 5;

	return 21;
}
