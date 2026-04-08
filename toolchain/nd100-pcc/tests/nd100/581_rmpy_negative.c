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
	if (mul(-3, 5) != -15) return 1;
	if (mul(5, -3) != -15) return 2;
	if (mul(-3, -5) != 15) return 3;
	if (mul(-1, 100) != -100) return 4;
	if (mul(100, -1) != -100) return 5;
	if (mul(-32, -1) != 32) return 6;
	return 21;
}
