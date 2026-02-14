int
bxor(int a, int b)
{
	return a ^ b;
}

int
main()
{
	int x;

	x = bxor(0377, 0252);
	return x;
}
