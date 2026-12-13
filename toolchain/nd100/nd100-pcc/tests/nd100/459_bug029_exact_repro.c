struct fakefile {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
};

main()
{
	struct fakefile f;
	int diff;
	int buf[32];

	f.base = (char *)buf;
	f.ptr = f.base;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	diff = f.ptr - f.base;
	if (diff != 12) return diff;
	return 0;
}
