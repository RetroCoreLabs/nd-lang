struct iob { int cnt; char *ptr; };

readbuf(s, n, p)
	char *s;
	int n;
	struct iob *p;
{
	int c;
	int i;

	i = 0;
	while (--n > 0 && (c = (--(p)->cnt >= 0 ? (int)(*(unsigned char *)(p)->ptr++) : -1)) != (-1)) {
		s[i] = c;
		i = i + 1;
		if (c == 10)
			break;
	}
	return i;
}

main()
{
	char data[8];
	char buf[8];
	struct iob f;
	int n;

	data[0] = 72;
	data[1] = 101;
	data[2] = 108;
	data[3] = 108;

	f.ptr = (char *)data;
	f.cnt = 4;

	n = readbuf(buf, 8, &f);
	if (n != 4) return 1;
	if (buf[0] != 72) return 2;
	if (buf[1] != 101) return 3;
	if (buf[2] != 108) return 4;
	if (buf[3] != 108) return 5;

	return 0;
}
