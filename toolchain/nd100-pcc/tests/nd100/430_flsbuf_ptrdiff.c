/* Bug 027: charptr subtraction in _flsbuf returns 0.
 * iop->_ptr - base where both are char* struct members.
 * Simulates the _flsbuf pattern: advance _ptr via
 * putc-style *_ptr++ = c, then subtract base.
 */
struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

char buffer[10];
struct _iobuf myiob;

main()
{
	char *base;
	int rn;

	myiob._base = buffer;
	myiob._ptr = buffer;
	myiob._cnt = 10;

	base = myiob._base;

	*myiob._ptr++ = 72;
	myiob._cnt--;
	*myiob._ptr++ = 101;
	myiob._cnt--;
	*myiob._ptr++ = 108;
	myiob._cnt--;
	*myiob._ptr++ = 108;
	myiob._cnt--;
	*myiob._ptr++ = 111;
	myiob._cnt--;

	rn = myiob._ptr - base;
	if (rn != 5) return rn;
	return 0;
}
