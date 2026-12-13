int my_strcmp(char *a, char *b)
{
	while (*a != 0 && *b != 0) {
		if (*a != *b) {
			if (*a < *b)
				return -1;
			return 1;
		}
		a = a + 1;
		b = b + 1;
	}
	if (*a == 0 && *b == 0)
		return 0;
	if (*a == 0)
		return -1;
	return 1;
}

int main()
{
	char buf[16];
	char *s;
	int r;

	s = "abc";
	r = my_strcmp(s, "abc");
	if (r != 0)
		return 1;

	r = my_strcmp("abc", "abd");
	if (r != -1)
		return 2;

	r = my_strcmp("abd", "abc");
	if (r != 1)
		return 3;

	r = my_strcmp("ab", "abc");
	if (r != -1)
		return 4;

	r = my_strcmp("abc", "ab");
	if (r != 1)
		return 5;

	r = my_strcmp("", "");
	if (r != 0)
		return 6;

	r = my_strcmp("", "a");
	if (r != -1)
		return 7;

	r = my_strcmp("a", "");
	if (r != 1)
		return 8;

	r = my_strcmp("xyz", "xyz");
	if (r != 0)
		return 9;

	return 0;
}
