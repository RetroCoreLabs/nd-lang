/* *p++ with cast expressions on RHS */
int buf[10];

test(x)
	int x;
{
	char *p;
	int i;

	p = (char *)buf;
	*p++ = (char)x;
	*p++ = (char)(x + 1);
	*p++ = (char)(x | 0200);

	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test(65);
}
