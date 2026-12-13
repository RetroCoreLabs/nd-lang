int
inc(int x)
{
	return x + 1;
}

int
dbl(int x)
{
	return x + x;
}

int
main()
{
	return dbl(inc(5));
}
