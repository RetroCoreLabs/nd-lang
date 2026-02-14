int
trunc_long(long x)
{
	return (int)x;
}

int
main()
{
	long val;

	val = 42;
	return trunc_long(val);
}
