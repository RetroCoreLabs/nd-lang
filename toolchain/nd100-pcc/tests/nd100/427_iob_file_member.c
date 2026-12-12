/* Bug 026: FILE struct _file member returns wrong value.
 * Exact _iob layout: cnt(int), ptr(char*=2w), base(char*=2w),
 * bufsiz(int), flag(short), file(char) = 8 words.
 * Tests reading _file through a struct pointer.
 */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

struct _iobuf iob[3];

int fileno(iop)
struct _iobuf *iop;
{
	return iop->_file;
}

main()
{
	char *p;

	iob[0]._file = 0;
	iob[0]._flag = 1;
	iob[1]._file = 1;
	iob[1]._flag = 2;
	iob[2]._file = 2;
	iob[2]._flag = 6;

	if (fileno(&iob[0]) != 0) return 10;
	if (fileno(&iob[1]) != 1) return 11;
	if (fileno(&iob[2]) != 2) return 12;

	return 0;
}
