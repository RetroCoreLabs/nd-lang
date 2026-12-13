/* charptr: full filbuf pattern with malloc and read */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

char *_smallbuf;
char *malloc(n) int n; { return 0; }
int read(fd, buf, n) int fd; char *buf; int n; { return 0; }

int filbuf(iop)
struct _iobuf *iop;
{
	int size;
	char c;

	if (iop->_base == 0) {
		if (iop->_flag & 04) {
			iop->_base = _smallbuf ? &_smallbuf[iop->_file] : &c;
		}
		if ((iop->_base = malloc(1024)) == 0) {
			iop->_flag |= 04;
		}
		iop->_bufsiz = 1024;
	}
	iop->_cnt = read(iop->_file, iop->_base,
		iop->_flag & 04 ? 1 : iop->_bufsiz);
	iop->_ptr = iop->_base;
	if (iop->_flag & 04 && iop->_base == &c)
		iop->_base = 0;
	if (--iop->_cnt < 0) {
		iop->_cnt = 0;
		return(-1);
	}
	return(*iop->_ptr++ & 0377);
}

int main()
{
	return 0;
}
