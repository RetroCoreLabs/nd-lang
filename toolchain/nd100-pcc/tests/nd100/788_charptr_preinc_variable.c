/* *++p = variable (pre-increment with variable RHS) */
int buf[10];

test(c)
	int c;
{
	char *p;
	int i;
	p = (char *)buf;
	*++p = c;
	*++p = 65;
	*++p = c;
	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test(42);
}
