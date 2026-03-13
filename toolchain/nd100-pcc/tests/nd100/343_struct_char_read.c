/*
 * Bug report: reading char member from struct fails
 * Error: "compiler error: gencode: ... lop != (O)REG"
 * Raw tree nodes dumped into assembly output.
 *
 * Writing char members works. Reading int members works.
 * Only reading char members fails.
 *
 * Affects: global structs, pointer-to-struct, stack structs.
 * The code generator has no table entry to handle U* char
 * from an address computed as NAME + ICON (struct base + offset).
 * Needs byte-extraction pattern (read word, shift/mask).
 *
 * Reproducer from: /tmp/pcc-nd100-char-read-bug.c
 */

struct foo {
	int x;
	char c;
	int y;
};

struct foo g;

int test_write()
{
	g.c = 42;
	return 0;
}

int test_read_int()
{
	return g.x;
}

int test_read_char()
{
	return g.c;
}

int main()
{
	g.x = 100;
	g.c = 42;
	g.y = 200;

	test_write();

	if (test_read_int() != 100) return 1;
	if (test_read_char() != 42) return 2;

	return 0;
}
