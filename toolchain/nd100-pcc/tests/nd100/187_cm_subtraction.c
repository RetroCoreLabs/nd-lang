/* Charptr subtraction (word-address level) */
struct iob { int _cnt; char *_ptr; char *_base; };

int test1(sp, q)
struct iob *sp;
char *q;
{
	/* charptr subtraction returns word-address difference */
	return sp->_ptr - q;
}

int test2(sp)
struct iob *sp;
{
	return sp->_ptr - sp->_base;
}

int main()
{
	struct iob io;
	char buf[10];
	io._ptr = &buf[6];
	io._base = &buf[0];
	io._cnt = 0;
	/* buf[6] = word 3 from base, buf[0] = word 0 from base */
	/* charptr subtract gives word-addr diff = 3 */
	if (test1(&io, &buf[0]) != 3) return 1;
	if (test2(&io) != 3) return 2;
	return 0;
}
