union intchar {
	int i;
	char c;
};

int
test_union()
{
	union intchar u;

	u.i = 0x4142;
	return u.c;
}

int
main()
{
	return test_union();
}
