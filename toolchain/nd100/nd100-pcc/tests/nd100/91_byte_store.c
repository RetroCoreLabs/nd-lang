void
write_byte(char *p, int val)
{
	*p = val;
}

int
main()
{
	char c;

	c = 0;
	write_byte(&c, 0x41);
	return c;
}
