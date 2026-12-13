/* Test: COLORMAP with char* struct member + char* parameter */
/* Reproducer for kern_subr.c uiomove pattern (Bug 019) */
/* Multiple char* (caddr_t) operations through struct pointers */

struct iovec {
	char *iov_base;
	int iov_len;
};

struct uio {
	struct iovec *uio_iov;
	int uio_iovcnt;
	int uio_offset;
	int uio_resid;
	int uio_rw;
};

int copyout();
int copyin();

uiomove(cp, n, uio)
char *cp;
int n;
struct uio *uio;
{
	struct iovec *iov;
	int error;
	int cnt;

	error = 0;
	while (n > 0 && uio->uio_resid) {
		iov = uio->uio_iov;
		cnt = iov->iov_len;
		if (cnt == 0) {
			uio->uio_iov++;
			uio->uio_iovcnt--;
			continue;
		}
		if (cnt > n)
			cnt = n;
		if (uio->uio_rw == 0)
			error = copyout(cp, iov->iov_base, cnt);
		else
			error = copyin(iov->iov_base, cp, cnt);
		if (error)
			return error;
		iov->iov_base += cnt;
		iov->iov_len -= cnt;
		uio->uio_resid -= cnt;
		uio->uio_offset += cnt;
		cp += cnt;
		n -= cnt;
	}
	return error;
}

int copyout(s, d, n) char *s, *d; int n; { return 0; }
int copyin(s, d, n) char *s, *d; int n; { return 0; }

int main()
{
	char buf[10];
	struct iovec iov;
	struct uio uio;
	int i;

	for (i = 0; i < 10; i++) buf[i] = i + 65;
	iov.iov_base = buf;
	iov.iov_len = 10;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_offset = 0;
	uio.uio_resid = 10;
	uio.uio_rw = 0;

	i = uiomove(buf, 10, &uio);
	if (i != 0) return 1;
	if (uio.uio_resid != 0) return 2;
	return 0;
}
