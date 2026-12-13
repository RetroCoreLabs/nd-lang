/*
 * test_printf.c - Printf format tests
 *
 * Tests various printf format specifiers.
 */

int printf();
int puts();

int
main()
{
	puts("=== Printf Tests ===");

	printf("decimal: %d\n", 42);
	printf("negative: %d\n", -7);
	printf("unsigned: %u\n", 42);
	printf("hex: %x\n", 255);
	printf("octal: %o\n", 255);
	printf("string: %s\n", "hello");
	printf("char: %c\n", 'A');
	printf("percent: %%\n");
	printf("padded: %5d\n", 42);
	printf("zero-padded: %04x\n", 42);

	puts("=== Done ===");
	return 0;
}
