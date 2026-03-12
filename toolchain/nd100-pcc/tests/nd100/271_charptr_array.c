/* Test: local char *av[] array operations (Fix #76) */

char *nulp;

int check(s, expected)
char *s;
int expected;
{
	if (*s != expected)
		return 1;
	return 0;
}

int
main()
{
	char *av[3];

	av[0] = "hello";
	av[1] = "world";
	av[2] = nulp;

	if (check(av[0], 'h'))
		return 1;
	if (check(av[1], 'w'))
		return 2;
	if (av[2] != 0)
		return 3;
	return 0;
}
