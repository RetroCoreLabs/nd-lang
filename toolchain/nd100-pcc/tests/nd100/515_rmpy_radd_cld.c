int gval;

int
rmpy_mul(a, b)
int a;
int b;
{
	gval = a;
	return gval * b;
}

int
main()
{
	int r;

	r = rmpy_mul(34, 2);
	if (r != 68) return 1;

	r = rmpy_mul(34, 20);
	if (r != 680) return 2;

	r = rmpy_mul(2, 34);
	if (r != 68) return 3;

	r = rmpy_mul(20, 34);
	if (r != 680) return 4;

	r = rmpy_mul(34, 0);
	if (r != 0) return 5;

	r = rmpy_mul(34, 100);
	if (r != 3400) return 6;

	return 21;
}
