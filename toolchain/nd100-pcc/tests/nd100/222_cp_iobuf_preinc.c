/* charptr: iobuf style pre-increment */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int t91(iop) struct _iobuf *iop; { return *++iop->_ptr; }

int main()
{
	struct _iobuf io;
	char buf[4];
	buf[0] = 65;
	buf[1] = 66;
	io._ptr = buf;
	if (t91(&io) != 66) return 1;
	return 0;
}
