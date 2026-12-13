/* Bug 028: write(fileno, base, rn) arg layout.
 * Tests that int + char* + int args are at correct
 * stack offsets: arg0(1w) + arg1(2w) + arg2(1w) = 4 words.
 * The charptr subtraction result as arg3 must not
 * collide with the charptr arg.
 */
char buf[20];
int written_fd;
int written_n;

struct iob {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	short flag;
	char file;
};

int fileno(iop) struct iob *iop; { return iop->file; }

main()
{
	struct iob io;
	char *base;
	int rn, n;

	io.base = buf;
	io.ptr = buf;
	io.file = 1;
	io.cnt = 20;
	io.flag = 2;
	io.bufsiz = 20;

	base = io.base;
	base[0] = 65;
	base[1] = 66;
	base[2] = 67;
	io.ptr = io.ptr + 3;

	n = mywrite(fileno(&io), base, rn = io.ptr - base);

	if (written_fd != 1) return 1;
	if (written_n != 3) return 2;
	if (rn != 3) return 3;
	return 0;
}

mywrite(fd, b, n)
int fd;
char *b;
int n;
{
	written_fd = fd;
	written_n = n;
	return n;
}
