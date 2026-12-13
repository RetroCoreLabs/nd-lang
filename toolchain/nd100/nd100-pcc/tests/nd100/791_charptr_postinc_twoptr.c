/* *dst++ = *src++ with variables (strcpy-like pattern) */
int sbuf[10];
int dbuf[10];

test()
{
	char *s;
	char *d;
	int i;

	s = (char *)sbuf;
	*s++ = 72;
	*s++ = 69;
	*s++ = 0;

	s = (char *)sbuf;
	d = (char *)dbuf;
	*d++ = *s++;
	*d++ = *s++;
	*d++ = *s++;

	i = (int)d - (int)(char *)dbuf;
	return i;
}

main()
{
	return test();
}
