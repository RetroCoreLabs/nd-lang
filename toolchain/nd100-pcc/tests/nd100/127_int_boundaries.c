int
main()
{
	int a;
	int b;
	a = 32767;
	a = a + 1;
	b = -32768;
	if (a != b)
		return 1;
	a = -32768;
	a = a - 1;
	b = 32767;
	if (a != b)
		return 2;
	return 0;
}
