int
many_args(a, b, c, d, e, f, g, h)
int a;
int b;
int c;
int d;
int e;
int f;
int g;
int h;
{
	int i, j, k, l, m;
	int sum;

	i = 100;
	j = 200;
	k = 300;
	l = 400;
	m = 500;

	sum = a + b + c + d + e + f + g + h + i + j + k + l + m;
	return sum;
}

int
main()
{
	int r;
	r = many_args(1, 2, 3, 4, 5, 6, 7, 8);
	if (r != 1500 + 36) return 1;
	return 21;
}
