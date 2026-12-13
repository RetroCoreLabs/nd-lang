/* Struct member charptr vs param charptr */
struct iob { int _cnt; char *_ptr; };

int test(sp, q)
struct iob *sp;
char *q;
{
	if (sp->_ptr >= q)
		return 1;
	return 0;
}

int main()
{
	struct iob io;
	char buf[10];
	io._cnt = 0;
	io._ptr = &buf[5];
	if (test(&io, &buf[3]) != 1) return 1;
	if (test(&io, &buf[7]) != 0) return 2;
	if (test(&io, &buf[5]) != 1) return 3;
	return 0;
}
