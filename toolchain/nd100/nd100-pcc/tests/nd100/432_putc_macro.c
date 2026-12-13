/* Bug 027: real putc macro pattern.
 * putc(x,p): --(p)->_cnt >= 0 ?
 *   (int)(*(unsigned char *)(p)->_ptr++ = (x)) : _flsbuf(x,p)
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
	struct _iobuf *p;
	char *base;
	int rn;

	myiob._base = buffer;
	myiob._ptr = buffer;
	myiob._cnt = 10;
	myiob._bufsiz = 10;
	myiob._flag = 2;
	myiob._file = 1;

	p = &myiob;

	(--(p)->_cnt >= 0 ?
	    (int)(*(unsigned char *)(p)->_ptr++ = (72)) : 0);
	(--(p)->_cnt >= 0 ?
	    (int)(*(unsigned char *)(p)->_ptr++ = (101)) : 0);
	(--(p)->_cnt >= 0 ?
	    (int)(*(unsigned char *)(p)->_ptr++ = (108)) : 0);
	(--(p)->_cnt >= 0 ?
	    (int)(*(unsigned char *)(p)->_ptr++ = (108)) : 0);
	(--(p)->_cnt >= 0 ?
	    (int)(*(unsigned char *)(p)->_ptr++ = (111)) : 0);

	base = myiob._base;
	rn = myiob._ptr - base;

	if (rn != 5) return rn;
	if (myiob._cnt != 5) return 20;

	return 0;
}
