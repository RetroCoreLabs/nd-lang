/* charptr: iobuf postinc + second deref */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int t92(iop) struct _iobuf *iop; { return *iop->_ptr++ + *iop->_ptr; }

int main()
{
	struct _iobuf io;
	char buf[4];
	buf[0] = 10;
	buf[1] = 20;
	io._ptr = buf;
	/* order undefined, just test compilation */
	t92(&io);
	return 0;
}
