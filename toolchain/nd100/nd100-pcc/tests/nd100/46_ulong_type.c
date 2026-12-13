unsigned long
add_ulong(unsigned long a, unsigned long b)
{
	return a + b;
}

int
main()
{
	unsigned long x;

	x = add_ulong(100, 200);
	return (int)x;
}
