int
test(c, l)
unsigned char c;
long l;
{
	if (c != 50) return 1;
	if (l != 100000L) return 2;
	return 21;
}

int
main()
{
	return test(50, 100000L);
}
