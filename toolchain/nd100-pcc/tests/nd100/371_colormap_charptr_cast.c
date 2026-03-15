/* Test: (int)charptr casts in OR expression */
/* Reproducer for kern_subr.c uiomove pattern */
/* Multiple char* to int casts in single expression */
struct iov { char *base; int len; };
int copyout(), copyin();
uiomove(cp, n, iov, rw)
char *cp;
int n, rw;
struct iov *iov;
{
	int cnt;
	cnt = iov->len;
	if (cnt > n) cnt = n;
	if ((cnt | (int)cp | (int)iov->base) & 1) {
		if (rw == 0)
			copyout(cp, iov->base, cnt);
		else
			copyin(iov->base, cp, cnt);
	}
	iov->base += cnt;
	cp += cnt;
	return 0;
}
int copyout(s, d, n) char *s, *d; int n; { return 0; }
int copyin(s, d, n) char *s, *d; int n; { return 0; }
int main()
{
	char buf[10];
	struct iov v;
	v.base = buf;
	v.len = 5;
	if (uiomove(buf, 10, &v, 0) != 0) return 1;
	return 0;
}
