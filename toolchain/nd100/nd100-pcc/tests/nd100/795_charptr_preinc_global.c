/* *++globalptr = variable (pre-increment on global charptr) */
/* Verify by reading back stored bytes */
char *gp;
int buf[10];

fill(c)
	int c;
{
	*gp = 0;
	*++gp = c;
	*++gp = (c | 0200);
	*++gp = (c & 077);
}

main()
{
	char *r;
	int v0, v1, v2, v3;
	gp = (char *)buf;
	fill(65);
	r = (char *)buf;
	v0 = *r++;
	v1 = *r++;
	v2 = *r++;
	v3 = *r++;
	if (v0 != 0) return 1;
	if (v1 != 65) return 2;
	if (v2 != (65 | 0200)) return 3;
	if (v3 != (65 & 077)) return 4;
	return 9;
}
