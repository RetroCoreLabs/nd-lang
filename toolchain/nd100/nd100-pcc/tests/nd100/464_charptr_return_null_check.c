char *get_ptr()
{
	static int buf[4];
	return (char *)buf;
}

main()
{
	char *p;
	p = get_ptr();
	if (p == 0) return 1;
	if (p != 0) return 0;
	return 2;
}
