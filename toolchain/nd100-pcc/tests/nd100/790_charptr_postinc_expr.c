/* *p++ = expression (OR, AND, shift with variable) */
int buf[10];

test(c)
	int c;
{
	char *p;
	int i;
	p = (char *)buf;
	*p++ = c | 0200;
	*p++ = c & 0177;
	*p++ = c + 1;
	*p++ = c - 1;
	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test(65);
}
