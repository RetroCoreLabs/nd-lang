/* String literals as charptrs.
 * "Hello" is packed in data segment, char* points to it.
 */

int my_strlen(s)
char *s;
{
	int n;
	n = 0;
	while (*s) {
		n = n + 1;
		s = s + 1;
	}
	return n;
}

int my_streq(a, b)
char *a;
char *b;
{
	while (*a == *b) {
		if (*a == 0) return 1;
		a = a + 1;
		b = b + 1;
	}
	return 0;
}

main()
{
	char *p;

	if (my_strlen("") != 0) return 1;
	if (my_strlen("A") != 1) return 2;
	if (my_strlen("AB") != 2) return 3;
	if (my_strlen("Hello") != 5) return 4;

	p = "Test";
	if (*p != 84) return 5;
	if (p[3] != 116) return 6;

	if (!my_streq("abc", "abc")) return 7;
	if (my_streq("abc", "abd")) return 8;

	return 0;
}
