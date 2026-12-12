int
compare_first(char *a, char *b)
{
	if (*a == *b)
		return 1;
	return 0;
}

int
main()
{
	return compare_first("hello", "help");
}
