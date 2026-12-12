/* charptr: struct member postinc with mask - isolated test */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int test(iop)
struct _iobuf *iop;
{
	return(*iop->_ptr++ & 0377);
}

int main()
{
	struct _iobuf io;
	char buf[4];
	buf[0] = 65;
	io._ptr = buf;
	if (test(&io) != 65) return 1;
	return 0;
}
