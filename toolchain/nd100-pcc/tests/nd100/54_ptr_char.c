int
get_char(char *p)
{
	return *p;
}

int
main()
{
	char buf[4];

	buf[0] = 65;
	buf[1] = 66;
	return get_char(buf);
}
