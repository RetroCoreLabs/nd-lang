/* Bug 027: *iop->_ptr++ pattern from putc macro.
 * Tests struct member charptr post-increment via pointer.
 * putc(c, iop): *iop->_ptr++ = c; iop->_cnt--;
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

void my_putc(c, iop)
int c;
struct _iobuf *iop;
{
	*iop->_ptr++ = c;
	iop->_cnt--;
}

main()
{
	char *base;
	int rn;

	myiob._base = buffer;
	myiob._ptr = buffer;
	myiob._cnt = 10;

	my_putc(72, &myiob);
	my_putc(101, &myiob);
	my_putc(108, &myiob);
	my_putc(108, &myiob);
	my_putc(111, &myiob);

	base = myiob._base;
	rn = myiob._ptr - base;

	if (rn != 5) return rn;
	if (myiob._cnt != 5) return 20;

	return 0;
}
