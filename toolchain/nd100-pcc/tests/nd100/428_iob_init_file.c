/* Bug 026: initialized _iob array _file member.
 * Tests that initialized FILE struct has correct _file byte.
 */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

struct _iobuf _iob[3] = {
	{ 0, (char *)0, (char *)0, 0, 1, 0 },
	{ 0, (char *)0, (char *)0, 0, 2, 1 },
	{ 0, (char *)0, (char *)0, 0, 6, 2 },
};

int fileno(iop)
struct _iobuf *iop;
{
	return iop->_file;
}

main()
{
	if (fileno(&_iob[0]) != 0) return 10;
	if (fileno(&_iob[1]) != 1) return 11;
	if (fileno(&_iob[2]) != 2) return 12;
	return 0;
}
