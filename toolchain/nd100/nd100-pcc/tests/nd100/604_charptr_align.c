char *
align(cp)
	char *cp;
{
	return cp - ((int)cp & 31);
}

char buf[64];

main()
{
	char *p;
	p = align(&buf[7]);
	if (p > &buf[7]) return 1;
	if (&buf[7] - p > 31) return 2;
	if (((int)p & 31) != 0) return 3;
	return 0;
}
