struct rec {
	int a;
	long l;
	int b;
};

int
main()
{
	struct rec x, y;

	x.a = 1;
	x.l = 100000L;
	x.b = 2;

	y = x;

	if (y.a != 1) return 1;
	if (y.l != 100000L) return 2;
	if (y.b != 2) return 3;

	return 21;
}
