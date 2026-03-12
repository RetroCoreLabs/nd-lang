/* charptr: iobuf ptr + cnt offset dereference */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int t93(iop) struct _iobuf *iop; { return *(iop->_ptr + iop->_cnt); }

int main()
{
	struct _iobuf io;
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	io._ptr = buf;
	io._cnt = 0;
	if (t93(&io) != 10) return 1;
	return 0;
}
