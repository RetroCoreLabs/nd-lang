int
test_locals()
{
	int a, b, c;

	a = 1;
	b = 2;
	c = a + b;
	return c;
}

int
main()
{
	return test_locals();
}
