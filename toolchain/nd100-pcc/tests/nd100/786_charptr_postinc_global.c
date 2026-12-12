/* *globalptr++ = variable (global charptr, shell argp pattern) */
/* Verify by reading back stored bytes, not pointer arithmetic */
char *argp;
int buf[20];

fill(c)
	int c;
{
	*argp++ = c;
	*argp++ = (c | 0200);
	*argp++ = (c & 0177);
}

main()
{
	char *r;
	int v1, v2, v3;
	argp = (char *)buf;
	fill(65);
	r = (char *)buf;
	v1 = *r++;
	v2 = *r++;
	v3 = *r++;
	if (v1 != 65) return 1;
	if (v2 != (65 | 0200)) return 2;
	if (v3 != (65 & 0177)) return 3;
	return 7;
}
