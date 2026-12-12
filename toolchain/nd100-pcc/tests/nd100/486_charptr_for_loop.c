int src[2];
int dst[2];

int
main()
{
	char *sp, *dp;
	int i;

	src[0] = 0x5152;
	src[1] = 0x5354;
	dst[0] = 0;
	dst[1] = 0;

	sp = (char *)src;
	dp = (char *)dst;
	for (i = 0; i < 4; i = i + 1)
		*dp++ = *sp++;

	if (dst[0] != 0x5152) return 1;
	if (dst[1] != 0x5354) return 2;

	dst[0] = 0;
	dst[1] = 0;
	sp = (char *)src;
	dp = (char *)dst;
	for (i = 0; i < 2; i = i + 1)
		*dp++ = *sp++;

	if (dst[0] != 0x5152) return 3;
	if (dst[1] != 0) return 4;

	return 21;
}
