int
xor_copy(d, s1, s2, n)
char *d;
char *s1;
char *s2;
int n;
{
	int c1, c2;

	while (n > 0) {
		c1 = *s1;
		c2 = *s2;
		*d = c1 ^ c2;
		d = d + 1;
		s1 = s1 + 1;
		s2 = s2 + 1;
		n = n - 1;
	}
	return 0;
}

int src1[2];
int src2[2];
int dst[2];
int canary[1];

int
main()
{
	char *p1, *p2, *dp;

	canary[0] = 0x5A5A;
	src1[0] = 0x4142;
	src1[1] = 0x4344;
	src2[0] = 0x0102;
	src2[1] = 0x0304;
	dst[0] = 0;
	dst[1] = 0;

	p1 = (char *)src1;
	p2 = (char *)src2;
	dp = (char *)dst;

	xor_copy(dp, p1, p2, 4);

	if (dst[0] != 0x4040) return 1;
	if (dst[1] != 0x4040) return 2;
	if (canary[0] != 0x5A5A) return 3;

	return 21;
}
