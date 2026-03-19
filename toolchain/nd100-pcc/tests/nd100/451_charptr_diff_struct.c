/* Bug 029 variant: char* diff via struct member.
 * iop->_ptr - iop->_base should return byte count.
 */
struct file {
	int flags;
	char *ptr;
	char *base;
	int cnt;
};

char buf[100];

int flush(iop)
	struct file *iop;
{
	int n;
	n = iop->ptr - iop->base;
	return n;
}

main()
{
	struct file f;
	f.base = buf;
	f.ptr = buf;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	f.ptr++;
	if (flush(&f) != 5) return 1;
	return 0;
}
