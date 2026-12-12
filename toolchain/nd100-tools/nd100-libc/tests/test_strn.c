/*
 * test_strn.c - Bounded string function tests
 *
 * Tests strncpy, strncmp, strncat, strrchr.
 */

int puts();
int strcmp();
char *strcpy();
char *strncpy();
int strncmp();
char *strncat();
char *strrchr();
char *strchr();

static void
ok(name, cond)
	char *name;
	int cond;
{
	if (cond) {
		puts(name);
		puts("  PASS");
	} else {
		puts(name);
		puts("  FAIL");
	}
}

static void
test_ncpy()
{
	char buf[16];

	strncpy(buf, "abcdef", 3);
	ok("strncpy partial", buf[0] == 'a' && buf[1] == 'b' && buf[2] == 'c');

	strncpy(buf, "XY", 5);
	ok("strncpy pad", buf[0] == 'X' && buf[1] == 'Y' && buf[2] == '\0');
}

static void
test_ncmp()
{
	ok("strncmp eq", strncmp("abcdef", "abcxxx", 3) == 0);
	ok("strncmp diff", strncmp("abcdef", "abzzzz", 3) < 0);
	ok("strncmp zero", strncmp("abc", "xyz", 0) == 0);
}

static void
test_ncat()
{
	char buf[16];

	strcpy(buf, "abc");
	strncat(buf, "defghij", 3);
	ok("strncat bounded", strcmp(buf, "abcdef") == 0);

	strcpy(buf, "abc");
	strncat(buf, "XY", 5);
	ok("strncat short", strcmp(buf, "abcXY") == 0);
}

static void
test_rchr()
{
	char *p;
	char *q;

	p = strrchr("hello", 'l');
	ok("strrchr last", *p == 'l');
	q = strchr("hello", 'l');
	ok("strrchr != 1st", p != q);
}

int
main()
{
	puts("=== Bounded Str Tests ===");
	test_ncpy();
	test_ncmp();
	test_ncat();
	test_rchr();
	puts("=== Done ===");
	return 0;
}
