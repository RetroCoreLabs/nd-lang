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
	if ((p = get_ptr()) == 0) return 1;
	if ((p = get_null()) != 0) return 2;
	return 0;
}
