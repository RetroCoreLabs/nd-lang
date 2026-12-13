/* *--globalptr = variable (pre-decrement on global charptr) */
/* Verify by reading back stored bytes */
char *gp;
int buf[10];

fill(c)
	int c;
{
	*--gp = c;
	*--gp = (c + 1);
	*--gp = 65;
}

main()
{
	char *r;
	int v0, v1, v2;
	gp = (char *)buf;
	gp = gp + 6;
	fill(72);
	r = (char *)buf;
	r = r + 3;
	v0 = *r++;
	v1 = *r++;
	v2 = *r++;
	if (v0 != 65) return 1;
	if (v1 != 73) return 2;
	if (v2 != 72) return 3;
	return 11;
}
