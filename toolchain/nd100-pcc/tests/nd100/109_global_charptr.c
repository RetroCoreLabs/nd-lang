char *gp;

int
load_byte(char *p)
{
	return *p;
}

int
main()
{
	char buf[2];

	gp = buf;
	*gp = 42;
	return load_byte(gp);
}
