int
test_cast(int a)
{
	char c;
	int x;

	c = (char)a;
	x = (int)c;
	return x;
}

int
main()
{
	return test_cast(65);
}
