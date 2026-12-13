/*
 * The 2.11BSD stdio getc and putc MACROS, verbatim, against the real
 * struct _iobuf layout, in the contexts BSD code uses them:
 *   return (getc(fp)) with register fp (upstream fgetc.c)
 *   while ((c = getc(fp)) != EOF)
 *   getc(&_iob[0]) (getchar)
 *   putc buffered, putc with full buffer (_flsbuf(c, p) arguments),
 *   putc line-buffered with and without newline.
 *
 * The ND-100 port replaced both macros by function calls because
 * they were reported to miscompile: the _ptr++ store-back used the
 * wrong base, and _flsbuf got both arguments in one stack slot.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

struct _iobuf {
	int	_cnt;
	char	*_ptr;
	char	*_base;
	int	_bufsiz;
	short	_flag;
	char	_file;
} _iob[3];

#define	FILE	struct _iobuf
#define	EOF	(-1)
#define	_IOLBF	0100

#define	getc(p)		(--(p)->_cnt>=0? (int)(*(unsigned char *)(p)->_ptr++):_filbuf(p))
#define putc(x, p)	(--(p)->_cnt >= 0 ?\
	(int)(*(unsigned char *)(p)->_ptr++ = (x)) :\
	(((p)->_flag & _IOLBF) && -(p)->_cnt < (p)->_bufsiz ?\
		((*(p)->_ptr = (x)) != '\n' ?\
			(int)(*(unsigned char *)(p)->_ptr++) :\
			_flsbuf(*(unsigned char *)(p)->_ptr, p)) :\
		_flsbuf((unsigned char)(x), p)))

char src[] = "ab\377cdefghijklmnopqrstuvwxyz";
int srcpos;
char ibuf[4];
char obuf[4];
int nfill;
int lastc;
FILE *lastp;
int nfls;

/* refill 4 bytes at a time from src, like 2.11 _filbuf */
_filbuf(p)
register FILE *p;
{
	int n;

	nfill++;
	n = 0;
	while (n < 4 && src[srcpos] != 0)
		ibuf[n++] = src[srcpos++];
	p->_base = ibuf;
	p->_ptr = ibuf;
	p->_cnt = n;
	if (--p->_cnt < 0) {
		p->_cnt = 0;
		return (EOF);
	}
	return (*p->_ptr++ & 0377);
}

_flsbuf(c, p)
int c;
register FILE *p;
{
	nfls++;
	lastc = c;
	lastp = p;
	p->_ptr = p->_base;
	p->_cnt = p->_bufsiz;
	return (c);
}

myfgetc(fp)
register FILE *fp;
{
	return (getc(fp));
}

setin(p)
FILE *p;
{
	srcpos = 0;
	nfill = 0;
	p->_cnt = 0;
	p->_ptr = 0;
	p->_base = 0;
	p->_bufsiz = 4;
	p->_flag = 0;
}

readall(fp)
register FILE *fp;
{
	register int c, n;

	n = 0;
	while ((c = getc(fp)) != EOF) {
		if (c != (src[n] & 0377))
			return (-1);
		n++;
	}
	return (n);
}

main()
{
	register FILE *fp;
	int c, k;

	fp = &_iob[2];
	setin(fp);
	if (myfgetc(fp) != 'a')
		return 1;
	if (myfgetc(fp) != 'b')
		return 2;
	if (myfgetc(fp) != 0377)
		return 3;
	if (myfgetc(fp) != 'c' || nfill != 1)
		return 4;
	if (myfgetc(fp) != 'd' || nfill != 2)
		return 5;

	setin(fp);
	if (readall(fp) != 27)
		return 6;

	setin(&_iob[0]);
	c = getc(&_iob[0]);
	k = getc(&_iob[0]);
	if (c != 'a' || k != 'b' || _iob[0]._ptr != ibuf + 2)
		return 7;

	fp = &_iob[1];
	fp->_base = obuf;
	fp->_ptr = obuf;
	fp->_bufsiz = 4;
	fp->_cnt = 4;
	fp->_flag = 0;
	nfls = 0;
	putc('w', fp);
	putc('x', fp);
	putc('y', fp);
	putc('z', fp);
	if (obuf[0] != 'w' || obuf[3] != 'z' || fp->_ptr != obuf + 4 || nfls)
		return 8;
	c = putc('Q', fp);
	if (nfls != 1 || lastc != 'Q' || lastp != fp || c != 'Q')
		return 9;

	fp->_flag = _IOLBF;
	fp->_ptr = obuf;
	fp->_cnt = 0;
	nfls = 0;
	c = putc('m', fp);
	if (c != 'm' || obuf[0] != 'm' || fp->_ptr != obuf + 1 || nfls)
		return 10;
	c = putc('\n', fp);
	if (nfls != 1 || lastc != '\n' || lastp != fp || obuf[1] != '\n')
		return 11;
	return 0;
}
