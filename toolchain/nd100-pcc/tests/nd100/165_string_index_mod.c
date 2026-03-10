char buf[20];
f(n, b, off) unsigned n; int b, off; {
	char *cp;
	cp = buf;
	*cp++ = "0123456789ABCDEF"[off + n % b];
}
int main() {
	char *p;
	p = buf;
	f(255, 16, 0);
	if (*p != 'F') return 1;
	f(10, 16, 0);
	if (*p != 'A') return 2;
	f(0, 16, 0);
	if (*p != '0') return 3;
	return 0;
}
