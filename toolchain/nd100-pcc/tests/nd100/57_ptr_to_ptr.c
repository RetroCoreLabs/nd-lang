void
set_indirect(int **pp, int val)
{
	**pp = val;
}

int
main()
{
	int x;
	int *p;

	p = &x;
	set_indirect(&p, 77);
	return x;
}
