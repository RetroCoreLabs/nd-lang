int data[10];

char *
get_ptr(base, idx)
char *base;
int idx;
{
	return base + idx;
}

int
main()
{
	char *base;
	int a0, a1, a3, a7;

	base = (char *)data;

	a0 = (int)get_ptr(base, 0);
	a1 = (int)get_ptr(base, 1);
	a3 = (int)get_ptr(base, 3);
	a7 = (int)get_ptr(base, 7);

	if (a1 - a0 != 1) return 1;
	if (a3 - a0 != 3) return 2;
	if (a7 - a0 != 7) return 3;
	if (a7 - a3 != 4) return 4;

	return 21;
}
