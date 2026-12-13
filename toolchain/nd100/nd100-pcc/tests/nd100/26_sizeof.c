int
test_sizeof()
{
	int a;
	char b;
	int *p;

	a = sizeof(int);
	a += sizeof(char);
	a += sizeof(p);
	return a;
}

int
main()
{
	return test_sizeof();
}
