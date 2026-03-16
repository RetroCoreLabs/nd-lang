/* Char and string fundamentals on ND100.
 * 2 chars per word. char* is T=word addr, X=byte offset.
 * Tests basic string operations via char pointers.
 */

int my_strlen(s)
char *s;
{
	int n;
	n = 0;
	while (*s != 0) {
		n = n + 1;
		s = s + 1;
	}
	return n;
}

int my_strcmp(a, b)
char *a;
char *b;
{
	while (*a == *b) {
		if (*a == 0)
			return 0;
		a = a + 1;
		b = b + 1;
	}
	return *a - *b;
}

void my_strcpy(dst, src)
char *dst;
char *src;
{
	while (*src != 0) {
		*dst = *src;
		dst = dst + 1;
		src = src + 1;
	}
	*dst = 0;
}

char buf1[20];
char buf2[20];

main()
{
	char *p;

	/* Test 1: strlen of string literal */
	if (my_strlen("Hello") != 5) return 1;

	/* Test 2: strlen of empty string */
	if (my_strlen("") != 0) return 2;

	/* Test 3: single char string */
	if (my_strlen("X") != 1) return 3;

	/* Test 4: strcmp equal */
	if (my_strcmp("abc", "abc") != 0) return 4;

	/* Test 5: strcmp not equal */
	if (my_strcmp("abc", "abd") == 0) return 5;

	/* Test 6: strcpy + strlen */
	my_strcpy(buf1, "Testing");
	if (my_strlen(buf1) != 7) return 6;

	/* Test 7: verify copied chars */
	p = buf1;
	if (p[0] != 84) return 7;
	if (p[1] != 101) return 8;
	if (p[6] != 103) return 9;
	if (p[7] != 0) return 10;

	/* Test 8: strcpy + strcmp */
	my_strcpy(buf2, "Testing");
	if (my_strcmp(buf1, buf2) != 0) return 11;

	/* Test 9: overwrite and compare */
	my_strcpy(buf2, "Other");
	if (my_strcmp(buf1, buf2) == 0) return 12;

	return 0;
}
