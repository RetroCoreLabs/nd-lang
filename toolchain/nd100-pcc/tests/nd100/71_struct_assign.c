struct pair {
	int a;
	int b;
};

int
test_assign()
{
	struct pair p;

	p.a = 5;
	p.b = 10;
	p.a = p.b + 1;
	return p.a;
}

int
main()
{
	return test_assign();
}
