int
mul_pair(num, size)
int num;
int size;
{
	return num * size;
}

int
main()
{
	int r;

	r = mul_pair(2, 34);
	if (r != 68) return 1;

	r = mul_pair(20, 34);
	if (r != 680) return 2;

	r = mul_pair(1, 34);
	if (r != 34) return 3;

	r = mul_pair(0, 34);
	if (r != 0) return 4;

	r = mul_pair(100, 34);
	if (r != 3400) return 5;

	r = 2 * 34;
	if (r != 68) return 6;

	r = 20 * 34;
	if (r != 680) return 7;

	return 21;
}
