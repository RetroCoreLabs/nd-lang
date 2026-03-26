struct iob { int cnt; char *ptr; char *base; int bufsiz; int flag; char fd; };

int readone(p)
register struct iob *p;
{
	return (--(p)->cnt >= 0 ? (int)(*((p)->ptr++)) : -1);
}

main()
{
	char buf[8];
	struct iob f;
	int c1, c2, c3, c4;

	buf[0] = 65;
	buf[1] = 66;
	buf[2] = 67;
	buf[3] = 68;

	f.ptr = buf;
	f.cnt = 4;

	c1 = readone(&f);
	c2 = readone(&f);
	c3 = readone(&f);
	c4 = readone(&f);

	if (c1 != 65) return 1;
	if (c2 != 66) return 2;
	if (c3 != 67) return 3;
	if (c4 != 68) return 4;
	return 0;
}
