static int
sum10(a, b, c, d, e, f, g, h, ii, j)
	int a; int b; int c; int d; int e;
	int f; int g; int h; int ii; int j;
{
	return a + b + c + d + e + f + g + h + ii + j;
}

int
main()
{
	int r;
	r = sum10(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
	if (r != 55)
		return 1;
	r = sum10(10, 9, 8, 7, 6, 5, 4, 3, 2, 1);
	if (r != 55)
		return 2;
	return 0;
}
