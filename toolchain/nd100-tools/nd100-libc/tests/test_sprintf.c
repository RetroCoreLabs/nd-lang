/*
 * test_sprintf.c - sprintf format tests
 *
 * Tests sprintf output into a buffer, then verifies
 * with strcmp and puts.
 */

int puts();
int sprintf();
int strcmp();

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
	char buf[32];
	int n;

	puts("=== Sprintf Tests ===");

	/* decimal */
	sprintf(buf, "%d", 42);
	ok("sprintf decimal", strcmp(buf, "42") == 0);

	/* negative */
	sprintf(buf, "%d", -7);
	ok("sprintf negative", strcmp(buf, "-7") == 0);

	/* hex */
	sprintf(buf, "%x", 255);
	ok("sprintf hex", strcmp(buf, "ff") == 0);

	/* octal */
	sprintf(buf, "%o", 255);
	ok("sprintf octal", strcmp(buf, "377") == 0);

	/* string */
	sprintf(buf, "hi %s", "world");
	ok("sprintf string", strcmp(buf, "hi world") == 0);

	/* char */
	sprintf(buf, "%c", 'Z');
	ok("sprintf char", strcmp(buf, "Z") == 0);

	/* percent */
	sprintf(buf, "100%%");
	ok("sprintf percent", strcmp(buf, "100%") == 0);

	/* width + zero pad */
	sprintf(buf, "%04x", 42);
	ok("sprintf zeropad", strcmp(buf, "002a") == 0);

	/* return value = length */
	n = sprintf(buf, "abc");
	ok("sprintf retval", n == 3);

	puts("=== Done ===");
	return 0;
}
