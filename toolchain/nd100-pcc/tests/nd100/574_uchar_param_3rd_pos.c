int
test(a, b, c, d)
int a;
int b;
unsigned char c;
int d;
{
	if (a != 1000) return 1;
	if (b != 2000) return 2;
	if (c != 99) return 3;
	if (d != 3000) return 4;
	return 21;
}

int
main()
{
	return test(1000, 2000, 99, 3000);
}
