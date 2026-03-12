/* charptr: iobuf style post-increment */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int t90(iop) struct _iobuf *iop; { return *iop->_ptr++; }

int main()
{
	struct _iobuf io;
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	io._ptr = buf;
	if (t90(&io) != 65) return 1;
	if (t90(&io) != 66) return 2;
	return 0;
}
