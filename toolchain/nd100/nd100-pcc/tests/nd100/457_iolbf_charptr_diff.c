struct iob { int cnt; char *ptr; char *base; int bufsiz; int flag; char file; };
char buf[512];
int last_n;

write(fd, data, n) int fd; char *data; int n; { last_n = n; return n; }

flsbuf(c, iop) int c; register struct iob *iop; {
	register char *base;
	register n, rn;
	base = iop->base;
	*iop->ptr++ = c;
	rn = iop->ptr - base;
	n = write(1, base, rn);
	iop->ptr = base;
	return c;
}

main() {
	struct iob f;
	f.cnt = 0;
	f.base = buf;
	f.ptr = buf;
	f.bufsiz = 512;
	f.flag = 0;
	f.file = 1;
	flsbuf(65, &f);
	if (last_n != 1) return last_n + 10;
	return 0;
}
