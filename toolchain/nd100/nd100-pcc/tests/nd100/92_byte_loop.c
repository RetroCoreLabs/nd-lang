int
strlen_loop(char *s)
{
	int len;

	len = 0;
	while (*s != 0) {
		len++;
		s++;
	}
	return len;
}

int
main()
{
	return strlen_loop("abcdef");
}
