int
test_array()
{
	int a[3];

	a[0] = 10;
	a[1] = 20;
	a[2] = 30;
	return a[1];
}

int
main()
{
	return test_array();
}
