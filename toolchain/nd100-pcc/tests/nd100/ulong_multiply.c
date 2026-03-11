unsigned long
umul(unsigned long a, unsigned long b)
{
	return a * b;
}

int
main()
{
	unsigned long r;

	r = umul(3, 7);
	if (r != 21)
		return 1;

	r = umul(1000, 50);
	if (r != 50000)
		return 2;

	r = umul(0, 12345);
	if (r != 0)
		return 3;

	return 0;
}
