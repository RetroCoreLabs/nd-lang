my_strcmp(s1, s2)
register char *s1, *s2;
{
	while (*s1 == *s2++)
		if (*s1++ == 0) return 0;
	return 1;
}

main()
{
	char a[4];
	char b[4];
	a[0] = 65; a[1] = 66; a[2] = 0;
	b[0] = 65; b[1] = 66; b[2] = 0;
	if (my_strcmp(a, b) != 0) return 1;

	b[1] = 67;
	if (my_strcmp(a, b) != 1) return 2;

	return 0;
}
