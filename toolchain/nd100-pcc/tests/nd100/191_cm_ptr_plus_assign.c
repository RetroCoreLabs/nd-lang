/* Charptr += struct member int */
struct iob { int _cnt; char *_ptr; };

int main()
{
	struct iob io;
	char buf[10];
	buf[0] = 10;
	buf[3] = 42;
	io._cnt = 3;
	io._ptr = &buf[0];
	io._ptr += io._cnt;
	return *io._ptr - 42;
}
