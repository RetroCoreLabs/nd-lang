int
test(c, val)
char c;
int val;
{
	if (c != 65) return 1;
	if (val != 1234) return 2;
	return 21;
}

int
main()
{
	return test(65, 1234);
}
