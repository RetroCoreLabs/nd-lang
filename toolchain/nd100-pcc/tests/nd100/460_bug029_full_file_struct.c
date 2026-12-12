struct file {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	short flag;
	char fil;
};

main()
{
	struct file f;
	int diff;
	int buf[32];

	f.cnt = 0;
	f.base = (char *)buf;
	f.ptr = f.base;
	f.bufsiz = 64;
	f.flag = 0;
	f.fil = 1;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	diff = f.ptr - f.base;
	if (diff != 12) return diff;
	return 0;
}
