int
count_chars(char *s, int ch)
{
	int n;

	n = 0;
	while (*s) {
		if (*s == ch)
			n++;
		s++;
	}
	return n;
}

int
main()
{
	return count_chars("hello world", 'l');
}
