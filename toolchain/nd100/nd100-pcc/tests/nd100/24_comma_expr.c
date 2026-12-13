int
test_comma(int a, int b)
{
	int x;

	x = (a + 1, b + 2);
	return x;
}

int
main()
{
	return test_comma(10, 20);
}
