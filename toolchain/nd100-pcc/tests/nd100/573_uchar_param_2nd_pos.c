int
test(a, c, b)
int a;
unsigned char c;
int b;
{
	if (a != 100) return 1;
	if (c != 42) return 2;
	if (b != 200) return 3;
	return 21;
}

int
main()
{
	return test(100, 42, 200);
}
