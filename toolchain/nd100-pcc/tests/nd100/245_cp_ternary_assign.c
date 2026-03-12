/* charptr ternary assign to struct member (filbuf pattern) */
struct iob {
	int cnt;
	char *ptr;
	char *base;
	int bufsiz;
	short flag;
	char file;
};

char smallbuf[8];

int setbase(iop, dflt)
struct iob *iop;
char *dflt;
{
	iop->base = smallbuf[0] ? &smallbuf[iop->file] : dflt;
	return *iop->base;
}

int main()
{
	struct iob s;
	char c;
	char *p;
	int r;

	p = smallbuf;
	*p = 0;
	c = 99;

	s.file = 2;
	r = setbase(&s, &c);
	if (r != 99) return 1;

	*p = 1;
	*(p+1) = 20;
	*(p+2) = 30;
	*(p+3) = 40;

	s.file = 3;
	r = setbase(&s, &c);
	if (r != 40) return 2;

	s.file = 1;
	r = setbase(&s, &c);
	if (r != 20) return 3;

	return 0;
}
