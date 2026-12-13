long
deref_long(long *p)
{
	return *p;
}

int
main()
{
	long val;

	val = 42;
	return (int)deref_long(&val);
}
