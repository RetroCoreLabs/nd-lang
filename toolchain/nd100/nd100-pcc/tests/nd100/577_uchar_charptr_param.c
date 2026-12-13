int data[4];

int
test(c, p)
unsigned char c;
char *p;
{
	if (c != 'X') return 1;
	if (p == 0) return 2;
	*p = c;
	return 21;
}

int
main()
{
	char *cp;
	int r;

	cp = (char *)data;
	r = test('X', cp);
	if (r != 21) return r;
	if (*cp != 'X') return 22;
	return 21;
}
