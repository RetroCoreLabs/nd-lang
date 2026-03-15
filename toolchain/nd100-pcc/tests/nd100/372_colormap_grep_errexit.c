/* Test: COLORMAP with register char* loop + char* function args */
/* Reproducer for grep.c compile() pattern */
int errexit(s1, s2) char *s1, *s2; { return 0; }
compile(ep, endbuf)
char *ep, *endbuf;
{
	register char *p;
	int c;
	p = ep;
	while (c = *p++) {
		if (c == 92) {
			c = *p++;
			*ep++ = c;
		}
	}
	errexit("error message\n", (char *)0);
	return 0;
}
int main()
{
	char buf[20];
	int i;
	for (i = 0; i < 19; i++) buf[i] = 65 + i;
	buf[19] = 0;
	compile(buf, buf + 20);
	return 0;
}
