struct file {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	short flag;
	char fil;
};

int buf[32];
int result;

flush(iop)
	register struct file *iop;
{
	register char *base;
	register n;
	base = iop->base;
	n = iop->ptr - base;
	result = n;
	return n;
}

main()
{
	struct file f;
	f.cnt = 0;
	f.base = (char *)buf;
	f.ptr = f.base;
	f.bufsiz = 64;
	f.flag = 0;
	f.fil = 1;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	f.ptr++; f.ptr++; f.ptr++; f.ptr++;
	flush(&f);
	if (result != 12) return result;
	return 0;
}
