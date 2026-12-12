int
my_strcpy(d, s)
char *d;
char *s;
{
	char c;
	do {
		c = *s++;
		*d++ = c;
	} while (c != 0);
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
	src[0] = 0x4849;
	src[1] = 0x0000;
	dst[0] = 0xFFFF;
	dst[1] = 0xFFFF;
	dst[2] = 0xFFFF;

	sp = (char *)src;
	dp = (char *)dst;
	my_strcpy(dp, sp);

	if (dst[0] != 0x4849) return 1;
	if (dst[1] != 0x00FF) return 2;
	if (canary[0] != 0x5A5A) return 3;

	return 21;
}
