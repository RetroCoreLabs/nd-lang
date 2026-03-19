char *get_ptr()
{
	static int buf[4];
	return (char *)buf;
}

char *get_null()
{
	return 0;
}

main()
{
	char *p;
	p = get_ptr();
	if (p != 0) {
		p = get_null();
		if (p != 0) return 1;
		return 0;
	}
	return 2;
}
