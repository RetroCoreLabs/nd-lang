struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

int _doprnt();

sprintf(str, fmt)
	char *str, *fmt;
{
	struct _iobuf _strbuf;
	int ret;

	_strbuf._flag = 02 | 010;
	_strbuf._ptr = str;
	_strbuf._cnt = 32767;
	_doprnt(fmt, &fmt + 1, &_strbuf);
	*_strbuf._ptr = 0;
	ret = _strbuf._ptr - str;
	return ret;
}

char result[100];

_doprnt(fmt, args, iop)
	char *fmt;
	int *args;
	struct _iobuf *iop;
{
	*iop->_ptr++ = 'H';
	*iop->_ptr++ = 'i';
}

main()
{
	int n;
	n = sprintf(result, "test");
	if (n != 2) return 1;
	return 0;
}
