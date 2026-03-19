struct iob { int cnt; char *ptr; char *base; int bufsiz; short flag; char fil; };
int buf[64];
int write_n;
int call_count;

write(fd, data, n) int fd; char *data; int n; { write_n = n; call_count++; return n; }
int fstat() { return -1; }
int isatty() { return 0; }
char *malloc() { return 0; }

real_flsbuf(c, iop)
	int c;
	register struct iob *iop;
{
	register char *base;
	register n, rn;
	char c1;
	int size;
	int stbuf[30];

	if (iop->flag & 0400) {
		iop->flag |= 02;
		iop->flag &= ~(020|01);
	}
	if ((iop->flag & 02) == 0)
		return(-1);
tryagain:
	if (iop->flag & 0200) {
		base = iop->base;
		*iop->ptr++ = c;
		if (iop->ptr >= base + iop->bufsiz || c == 10) {
			int fd;
			rn = iop->ptr - base;
			fd = iop->fil;
			n = write(fd, base, rn);
			iop->ptr = base;
			iop->cnt = 0;
		} else
			rn = n = 0;
	} else if (iop->flag & 04) {
		int fd;
		c1 = (c << 8);
		rn = 1;
		fd = iop->fil;
		n = write(fd, (char *)&c1, rn);
		iop->cnt = 0;
	} else {
		if ((base = iop->base) == 0) {
			size = 1024;
			if ((iop->base = base = malloc(size)) == 0) {
				iop->flag |= 04;
				goto tryagain;
			}
			iop->flag |= 010;
			iop->bufsiz = size;
			if (isatty(iop->fil)) {
				iop->flag |= 0200;
				iop->ptr = base;
				goto tryagain;
			}
			rn = n = 0;
		} else if ((rn = n = iop->ptr - base) > 0) {
			int fd;
			iop->ptr = base;
			fd = iop->fil;
			n = write(fd, base, n);
		}
		iop->cnt = iop->bufsiz - 1;
		*base++ = c;
		iop->ptr = base;
	}
	if (rn != n) {
		iop->flag |= 040;
		return(-1);
	}
	return(c);
}

main()
{
	struct iob f;
	int i;

	call_count = 0;
	f.cnt = 0;
	f.base = (char *)buf;
	f.ptr = f.base;
	f.bufsiz = 128;
	f.flag = 02 | 0200;
	f.fil = 1;

	for (i = 0; i < 12; i++)
		real_flsbuf(65 + i, &f);

	real_flsbuf(10, &f);

	if (write_n != 13) return write_n + 100;
	if (call_count != 1) return call_count + 50;
	return 0;
}
