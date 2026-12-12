/* *p++ = func() (function return value stored via postinc) */
int buf[10];

getval()
{
	return 42;
}

getval2(x)
	int x;
{
	return x + 1;
}

test()
{
	char *p;
	int i;

	p = (char *)buf;
	*p++ = getval();
	*p++ = getval2(10);
	*p++ = getval();

	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test();
}
