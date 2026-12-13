int gv;

int
mul(a, b)
int a;
int b;
{
	gv = a;
	return gv * b;
}

int
main()
{
	if (mul(0, 100) != 0) return 1;
	if (mul(100, 0) != 0) return 2;
	if (mul(0, 0) != 0) return 3;
	if (mul(1, 100) != 100) return 4;
	if (mul(100, 1) != 100) return 5;
	if (mul(1, 1) != 1) return 6;
	if (mul(1, -1) != -1) return 7;
	if (mul(-1, 1) != -1) return 8;
	return 21;
}
