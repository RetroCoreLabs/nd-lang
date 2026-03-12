/*
 * Regression test for chain assignment of NULL to char* struct members.
 * Bug: iop->_base = iop->_ptr = 0 used X as both index base and
 * null pointer low word, storing struct pointer instead of zero.
 * Fix #72.
 */

struct file {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
};

int errors;

assign_both(iop)
	struct file *iop;
{
	iop->_base = iop->_ptr = 0;
}

main()
{
	struct file f;

	errors = 0;

	f._cnt = 42;
	f._bufsiz = 99;
	f._ptr = "hello";
	f._base = "world";

	assign_both(&f);

	/* both char* fields must be null (2 words each: word addr + byte idx) */
	if (f._ptr != 0)
		errors = errors + 1;
	if (f._base != 0)
		errors = errors + 1;

	/* surrounding fields must be untouched */
	if (f._cnt != 42)
		errors = errors + 10;
	if (f._bufsiz != 99)
		errors = errors + 10;

	exit(errors);
}
