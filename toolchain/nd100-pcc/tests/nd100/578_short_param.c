int
test(s, val)
short s;
int val;
{
	if (s != 1234) return 1;
	if (val != 5678) return 2;
	return 21;
}

int
main()
{
	return test(1234, 5678);
}
