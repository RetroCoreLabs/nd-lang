int
read_byte(char *p)
{
	return *p;
}

int
main()
{
	char c;

	c = 0x42;
	return read_byte(&c);
}
