/* multiple *p++ = var with different variables */
int buf[20];

test(a, b, c, d)
	int a, b, c, d;
{
	char *p;
	int i;
	p = (char *)buf;
	*p++ = a;
	*p++ = b;
	*p++ = c;
	*p++ = d;
	*p++ = a;
	*p++ = b;
	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test(10, 20, 30, 40);
}
