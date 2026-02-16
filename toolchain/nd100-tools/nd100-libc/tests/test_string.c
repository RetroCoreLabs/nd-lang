/*
 * test_string.c - Core string function tests
 */

int puts();
unsigned int strlen();
char *strcpy();
int strcmp();
char *strcat();
char *strchr();
void *memset();
void *memcpy();
int memcmp();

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
test_core()
{
	char buf[16];

	ok("strlen", strlen("Hello") == 5);
	strcpy(buf, "test");
	ok("strcpy", strcmp(buf, "test") == 0);
	ok("strcmp eq", strcmp("abc", "abc") == 0);
	ok("strcmp lt", strcmp("abc", "abd") < 0);
	strcpy(buf, "Hi");
	strcat(buf, " You");
	ok("strcat", strcmp(buf, "Hi You") == 0);
}

static void
test_more()
{
	char buf[16];
	char *p;

	p = strchr("hello", 'l');
	ok("strchr", *p == 'l');
	memset(buf, 'B', 4);
	buf[4] = '\0';
	ok("memset", strcmp(buf, "BBBB") == 0);
	strcpy(buf, "src");
	memcpy(buf + 8, buf, 4);
	ok("memcmp", memcmp("abc", "abc", 3) == 0);
}

int
main()
{
	puts("=== String Tests ===");
	test_core();
	test_more();
	puts("=== Done ===");
	return 0;
}
