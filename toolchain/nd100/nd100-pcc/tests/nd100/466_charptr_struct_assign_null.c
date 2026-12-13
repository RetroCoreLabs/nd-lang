struct iob { int cnt; char *base; };

char *alloc()
{
	static int buf[64];
	return (char *)buf;
}

main()
{
	struct iob f;
	char *base;
	f.base = 0;
	if ((f.base = base = alloc()) == 0) return 1;
	if (base == 0) return 2;
	if (f.base == 0) return 3;
	return 0;
}
