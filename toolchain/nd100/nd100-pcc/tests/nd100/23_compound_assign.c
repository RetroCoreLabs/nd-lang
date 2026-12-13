int
test_compound(int a)
{
	int x;

	x = a;
	x += 5;
	x -= 2;
	x *= 3;
	return x;
}

int
main()
{
	return test_compound(10);
}
