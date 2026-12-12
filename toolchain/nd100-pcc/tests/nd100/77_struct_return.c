struct pair {
	int a;
	int b;
};

struct pair
make_pair(int x, int y)
{
	struct pair p;

	p.a = x;
	p.b = y;
	return p;
}

int
main()
{
	struct pair r;

	r = make_pair(10, 20);
	return r.a + r.b;
}
