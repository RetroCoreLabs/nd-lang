int data[10];

int
is_odd(p)
char *p;
{
	return (int)p & 1;
}

int
main()
{
	char *base;

	base = (char *)data;

	if (is_odd(base + 0) != 0) return 1;
	if (is_odd(base + 1) != 1) return 2;
	if (is_odd(base + 2) != 0) return 3;
	if (is_odd(base + 3) != 1) return 4;
	if (is_odd(base + 4) != 0) return 5;
	if (is_odd(base + 7) != 1) return 6;

	return 21;
}
