int
medium_locals()
{
	int a, b, c, d, e, f, g, h;
	int i, j, k, l, m, n, o, p;
	int q, r, s, t, u, v, w, x;
	int y, z;
	int total;

	a = 10;
	b = 20;
	c = 30;
	x = 40;
	y = 50;
	z = 60;

	total = a + b + c + x + y + z;
	return total;
}

int
main()
{
	if (medium_locals() != 210) return 1;
	return 21;
}
