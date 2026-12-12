int
test(a, b, c, d)
unsigned char a;
unsigned char b;
unsigned char c;
unsigned char d;
{
	if (a != 1) return 1;
	if (b != 2) return 2;
	if (c != 3) return 3;
	if (d != 4) return 4;
	return 21;
}

int
main()
{
	return test(1, 2, 3, 4);
}
