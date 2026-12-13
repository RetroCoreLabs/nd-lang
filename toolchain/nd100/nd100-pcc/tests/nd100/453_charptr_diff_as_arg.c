struct iob {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
};

char buf[512];
int last_n;

write(fd, data, n) int fd; char *data; int n; {
	last_n = n;
	return n;
}

flush(iop)
	register struct iob *iop;
{
	register char *base;
	base = iop->base;
	/* Subtraction result used DIRECTLY as arg, not stored to var */
	write(1, base, iop->ptr - base);
}

main()
{
	struct iob f;
	f.base = buf;
	f.ptr = buf;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	flush(&f);
	if (last_n != 5) return 1;
	return 0;
}
