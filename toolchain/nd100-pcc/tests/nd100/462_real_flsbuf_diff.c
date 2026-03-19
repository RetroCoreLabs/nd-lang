struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int write_count;

write(fd, data, n) int fd; char *data; int n; {
	write_count = n;
	return n;
}

int fstat() { return -1; }
int isatty() { return 0; }
char *malloc() { return 0; }

static
real_flsbuf(c, iop)
	int c;
	register struct _iobuf *iop;
{
	register char *base;
	register n, rn;
	char c1;
	int size;
	int stbuf[20];

	if (iop->_flag & 0400) {
		iop->_flag |= 02;
		iop->_flag &= ~(020|01);
	}
	if ((iop->_flag & 02) == 0)
		return(-1);
tryagain:
	if (iop->_flag & 0200) {
		base = iop->_base;
		*iop->_ptr++ = c;
		if (iop->_ptr >= base + iop->_bufsiz || c == 10) {
			int fd;
			rn = iop->_ptr - base;
			fd = iop->_file;
			n = write(fd, base, rn);
			iop->_ptr = base;
			iop->_cnt = 0;
		} else
			rn = n = 0;
	} else if (iop->_flag & 04) {
		int fd;
		c1 = (c << 8);
		rn = 1;
		fd = iop->_file;
		n = write(fd, (char *)&c1, rn);
		iop->_cnt = 0;
	} else {
		if ((base = iop->_base) == 0) {
			size = 1024;
			if ((iop->_base = base = malloc(size)) == 0) {
				iop->_flag |= 04;
				goto tryagain;
			}
			iop->_flag |= 010;
			iop->_bufsiz = size;
			rn = n = 0;
		} else if ((rn = n = iop->_ptr - base) > 0) {
			int fd;
			iop->_ptr = base;
			fd = iop->_file;
			n = write(fd, base, n);
		}
		iop->_cnt = iop->_bufsiz - 1;
		*base++ = c;
		iop->_ptr = base;
	}
	if (rn != n) {
		iop->_flag |= 040;
		return(-1);
	}
	return(c);
}

int buf[64];

main()
{
	struct _iobuf f;
	int i;

	f._cnt = 0;
	f._base = (char *)buf;
	f._ptr = f._base;
	f._bufsiz = 128;
	f._flag = 02 | 0200;
	f._file = 1;

	for (i = 0; i < 12; i++)
		real_flsbuf(65 + i, &f);

	if (write_count != 12) return write_count;
	return 0;
}
