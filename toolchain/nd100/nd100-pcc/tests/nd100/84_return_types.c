int
ret_int()
{
	return 42;
}

char
ret_char()
{
	return 'A';
}

int *
ret_ptr(int *p)
{
	return p;
}

int
main()
{
	int x;
	int *p;

	x = ret_int();
	x += ret_char();
	p = ret_ptr(&x);
	return *p;
}
