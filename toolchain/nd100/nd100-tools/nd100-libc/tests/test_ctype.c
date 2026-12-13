/*
 * test_ctype.c - Character classification tests
 *
 * Tests toupper, tolower.
 */

int puts();
int toupper();
int tolower();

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

int
main()
{
	puts("=== Ctype Tests ===");

	ok("toupper a", toupper('a') == 'A');
	ok("toupper Z", toupper('Z') == 'Z');
	ok("toupper 5", toupper('5') == '5');
	ok("tolower A", tolower('A') == 'a');
	ok("tolower z", tolower('z') == 'z');
	ok("tolower 5", tolower('5') == '5');

	puts("=== Done ===");
	return 0;
}
