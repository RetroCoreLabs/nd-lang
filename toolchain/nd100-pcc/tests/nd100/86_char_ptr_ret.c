char *
skip_spaces(char *s)
{
	while (*s == ' ')
		s++;
	return s;
}

int
main()
{
	char *r;

	r = skip_spaces("   hi");
	return *r;
}
