struct rec {
	int a;
	int b;
};

int
main()
{
	struct rec x, y, z;

	x.a = 5;
	x.b = 10;

	z = y = x;

	if (y.a != 5) return 1;
	if (y.b != 10) return 2;
	if (z.a != 5) return 3;
	if (z.b != 10) return 4;

	x.a = 999;
	if (y.a != 5) return 5;
	if (z.a != 5) return 6;

	return 21;
}
