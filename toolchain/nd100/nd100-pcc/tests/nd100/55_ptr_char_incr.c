int
strlen_manual(char *s)
{
	int n;

	n = 0;
	while (*s++) {
		n++;
	}
	return n;
}

int
main()
{
	return strlen_manual("hello");
}
