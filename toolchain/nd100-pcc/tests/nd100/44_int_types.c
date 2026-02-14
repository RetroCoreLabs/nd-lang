int
test_int(int a)
{
	unsigned int u;

	u = a;
	u = u + 1;
	return u;
}

int
main()
{
	return test_int(41);
}
