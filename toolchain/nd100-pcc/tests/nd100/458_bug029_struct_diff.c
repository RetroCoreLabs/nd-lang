struct fakefile {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
};

char buf[64];

main()
{
	struct fakefile f;
	int diff;

	f.base = (char *)buf;
	f.ptr = f.base;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;

	diff = f.ptr - f.base;
	if (diff != 12) return 1;

	return 0;
}
