int
read_iox()
{
	int val;

	asm("iox 0306" : "=a"(val));
	return val;
}

int
main()
{
	return read_iox();
}
