/* Struct charptr + struct int arithmetic - COLORMAP pressure */
struct iob { int _cnt; char *_ptr; };

int test(sp, q)
struct iob *sp;
char *q;
{
	if (sp->_ptr >= q + sp->_cnt)
		return 1;
	return 0;
}

int main()
{
	struct iob io;
	char buf[10];
	io._ptr = &buf[6];
	io._cnt = 3;
	if (test(&io, &buf[0]) != 1) return 1;
	io._ptr = &buf[2];
	if (test(&io, &buf[0]) != 0) return 2;
	io._cnt = 2;
	io._ptr = &buf[2];
	if (test(&io, &buf[0]) != 1) return 3;
	return 0;
}
