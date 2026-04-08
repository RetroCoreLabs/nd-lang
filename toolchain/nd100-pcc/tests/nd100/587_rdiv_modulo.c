int ga;
int gb;

int
modulo(a, b)
int a;
int b;
{
	ga = a;
	gb = b;
	return ga % gb;
}

int
main()
{
	if (modulo(10, 3) != 1) return 1;
	if (modulo(20, 4) != 0) return 2;
	if (modulo(7, 5) != 2) return 3;
	if (modulo(100, 7) != 2) return 4;
	if (modulo(15, 1) != 0) return 5;
	return 21;
}
