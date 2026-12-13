int ga;
int gb;

int
divide(a, b)
int a;
int b;
{
	ga = a;
	gb = b;
	return ga / gb;
}

int
main()
{
	if (divide(20, 4) != 5) return 1;
	if (divide(100, 10) != 10) return 2;
	if (divide(7, 2) != 3) return 3;
	if (divide(-20, 4) != -5) return 4;
	if (divide(20, -4) != -5) return 5;
	if (divide(-20, -4) != 5) return 6;
	if (divide(0, 10) != 0) return 7;
	if (divide(15, 1) != 15) return 8;
	return 21;
}
