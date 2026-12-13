int
main()
{
	unsigned long a;
	unsigned long b;
	a = 0x80000000UL;
	b = 0x7FFFFFFFUL;
	if (!(a > b))
		return 1;
	if (a < b)
		return 2;
	a = 0xFFFFFFFFUL;
	b = 0UL;
	if (!(a > b))
		return 3;
	a = 0UL;
	b = 0UL;
	if (a != b)
		return 4;
	return 0;
}
