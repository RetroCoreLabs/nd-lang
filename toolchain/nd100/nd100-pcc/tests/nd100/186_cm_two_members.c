/* Two struct member charptrs + arithmetic */
struct iob { int _cnt; char *_ptr; char *_base; };

int test(sp)
struct iob *sp;
{
	if (sp->_ptr >= sp->_base + sp->_cnt)
		return 1;
	return 0;
}

int main()
{
	struct iob io;
	char buf[10];
	io._ptr = &buf[6];
	io._base = &buf[0];
	io._cnt = 3;
	if (test(&io) != 1) return 1;
	io._ptr = &buf[2];
	if (test(&io) != 0) return 2;
	return 0;
}
