int
main()
{
	int a;
	a = 32767;
	a = a + 1;
	if (a != -32768)
		return 1;
	a = -32768;
	a = a - 1;
	if (a != 32767)
		return 2;
	return 0;
}
