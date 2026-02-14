int
ptr_eq(int *a, int *b)
{
	if (a == b)
		return 1;
	return 0;
}

int
main()
{
	int x;
	int *p, *q;

	p = &x;
	q = &x;
	return ptr_eq(p, q);
}
