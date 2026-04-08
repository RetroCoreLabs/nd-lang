int data[20];

int
main()
{
	char *p;
	int a, b, c, d, e;

	p = (char *)data;

	a = (int)(p + 0)  & ~3;
	b = (int)(p + 1)  & ~3;
	c = (int)(p + 4)  & ~3;
	d = (int)(p + 5)  & ~3;
	e = (int)(p + 8)  & ~3;

	if (a != b) return 1;
	if (c == a) return 2;
	if (c != d) return 3;
	if (e == c) return 4;
	if (c - a != 4) return 5;
	if (e - c != 4) return 6;

	return 21;
}
