/* Charptr temp - still needs 2 CLASSB */
struct iob { int _cnt; char *_ptr; };

int test(sp, q)
struct iob *sp;
char *q;
{
	char *tmp;
	tmp = q + sp->_cnt;
	if (sp->_ptr >= tmp)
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
	return 0;
}
