int val;

int
mul_reg(a, b)
int a;
int b;
{
	val = a;
	return val * b;
}

int
main()
{
	int r;

	r = mul_reg(40, 34);
	if (r != 1360) return 1;

	r = mul_reg(100, 100);
	if (r != 10000) return 2;

	r = mul_reg(3, 5);
	if (r != 15) return 3;

	r = mul_reg(-5, 3);
	if (r != -15) return 4;

	r = mul_reg(200, 100);
	if (r != 20000) return 5;

	r = mul_reg(0, 12345);
	if (r != 0) return 6;

	r = mul_reg(1, 1);
	if (r != 1) return 7;

	return 21;
}
