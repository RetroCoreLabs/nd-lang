/* Bug #031: char-typed FUNARG gets 0-word width, shifting
 * subsequent char* args.  fileno(p) returns char, so
 * write(fileno(stdout), buf, n) misaligns buf and n.
 */
struct file { int cnt; char fd; };

int check(fd, buf, n)
int fd;
char *buf;
int n;
{
	if (fd != 1) return 1;
	if (n != 10) return 2;
	return 0;
}

main()
{
	char *buff;
	int n, offset;
	struct file f;
	char *malloc();
	int r;

	buff = malloc(64);
	n = 10;
	offset = 0;
	f.fd = 1;
	r = check(f.fd, &buff[offset], n);
	return r;
}
