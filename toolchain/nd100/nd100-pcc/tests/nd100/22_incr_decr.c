int
test_incr(int a)
{
	int x;

	x = a;
	x++;
	++x;
	x--;
	return x;
}

int
main()
{
	return test_incr(10);
}
