/* charptr: filbuf ternary assign - COLORMAP trigger */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

char *_smallbuf;

int filbuf(iop)
struct _iobuf *iop;
{
	char c;
	iop->_base = _smallbuf ? &_smallbuf[iop->_file] : &c;
	return(*iop->_ptr++ & 0377);
}

int main()
{
	return 0;
}
