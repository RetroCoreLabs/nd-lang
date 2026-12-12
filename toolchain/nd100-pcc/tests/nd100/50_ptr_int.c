int
set_via_ptr(int *p, int val)
{
	*p = val;
	return *p;
}

int
main()
{
	int x;

	set_via_ptr(&x, 42);
	return x;
}
