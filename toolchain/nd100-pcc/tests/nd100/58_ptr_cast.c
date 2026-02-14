int
test_ptr_cast()
{
	int x;
	int *ip;
	char *cp;

	x = 0x4142;
	ip = &x;
	cp = (char *)ip;
	return *cp;
}

int
main()
{
	return test_ptr_cast();
}
