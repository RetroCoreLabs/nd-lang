/* FILE struct (_iob) layout verification.
 * sizeof(FILE) must be 8 words = 16 bytes.
 * Fields: _cnt(int), _ptr(char*=2words), _base(char*=2words),
 *         _bufsiz(int), _flag(short), _file(char)
 * = 1+2+2+1+1+1 = 8 words
 * No padding after _file (Bug #032 .space fix).
 */

struct _iobuf {
	int _cnt;
	char *_ptr;
	char *_base;
	int _bufsiz;
	short _flag;
	char _file;
};

main()
{
	/* sizeof(struct _iobuf) should be 16 bytes = 8 words */
	if (sizeof(struct _iobuf) != 16) return 1;

	/* Verify field offsets via a local struct */
	{
		struct _iobuf f;
		char *base;
		int off_cnt, off_flag, off_file;

		base = (char *)&f;
		f._cnt = 0;
		f._flag = 0;
		f._file = 0;

		/* These just test sizeof is consistent */
		if (sizeof(f) != 16) return 2;
	}

	return 0;
}
