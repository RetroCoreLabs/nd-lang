int
main()
{
	unsigned int a;
	unsigned int b;
	unsigned int q;
	unsigned int r;
	a = 65535;
	b = 256;
	q = a / b;
	r = a % b;
	if (q != 255)
		return 1;
	if (r != 255)
		return 2;
	a = 7;
	b = 3;
	if (a / b != 2)
		return 3;
	if (a % b != 1)
		return 4;
	return 0;
}
