/* Bug 029: flsbuf pattern - iop->_ptr - base where base is register char*.
 * This is the exact pattern from BSD flsbuf.c.
 */
struct iob {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	int flag;
};

char buf[512];
int writecount;

write(fd, data, n)
	int fd;
	char *data;
	int n;
{
	writecount = n;
	return n;
}

flsbuf(c, iop)
	int c;
	register struct iob *iop;
{
	register char *base;
	register n, rn;

	base = iop->base;
	*iop->ptr++ = c;
	rn = iop->ptr - base;
	n = write(1, base, rn);
	iop->ptr = base;
	return c;
}

main()
{
	struct iob f;
	f.cnt = 0;
	f.base = buf;
	f.ptr = buf;
	f.bufsiz = 512;
	f.flag = 0;

	flsbuf(65, &f);
	if (writecount != 1) return 1;

	return 0;
}
