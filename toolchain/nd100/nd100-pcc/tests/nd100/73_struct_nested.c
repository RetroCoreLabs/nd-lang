struct inner {
	int x;
};

struct outer {
	struct inner in;
	int y;
};

int
test_nested()
{
	struct outer o;

	o.in.x = 10;
	o.y = 20;
	return o.in.x + o.y;
}

int
main()
{
	return test_nested();
}
