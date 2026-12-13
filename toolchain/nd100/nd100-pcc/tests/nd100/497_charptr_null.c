int data[2];

int
is_null(p)
char *p;
{
	if (p == 0) return 1;
	return 0;
}

int
is_not_null(p)
char *p;
{
	if (p != 0) return 1;
	return 0;
}

int
main()
{
	char *p;

	p = 0;
	if (p != 0) return 1;
	if (!is_null(p)) return 2;
	if (is_not_null(p)) return 3;

	p = (char *)data;
	if (p == 0) return 4;
	if (is_null(p)) return 5;
	if (!is_not_null(p)) return 6;

	p = 0;
	if (p) return 7;

	p = (char *)data;
	if (!p) return 8;

	return 21;
}
