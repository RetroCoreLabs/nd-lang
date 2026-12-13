/* *p++ = (c|0x8000) (shell MARK pattern, large values in A) */
int buf[10];

test(c)
	int c;
{
	char *p;
	int i;
	int mark;
	mark = 0100000;
	p = (char *)buf;
	*p++ = (c | mark);
	*p++ = c;
	*p++ = (c | mark);
	i = (int)p - (int)(char *)buf;
	return i;
}

main()
{
	return test(32);
}
