/* Bug 026: char struct member read returns wrong value.
 * struct _iobuf { ...; char _file; };
 * fd = iop->_file returns 244 instead of 1 for stdout.
 * The char member is at a word-aligned position in the
 * struct. Reading it should get the correct byte value.
 */
struct iob {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	short flag;
	char file;
};

struct iob myiob;

main()
{
	char *p;

	myiob.cnt = 0;
	myiob.bufsiz = 0;
	myiob.flag = 2;
	myiob.file = 1;

	if (myiob.file != 1) return myiob.file;
	return 0;
}
