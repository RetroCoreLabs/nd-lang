/* Bug: char member store at absolute address goes to BSS shadow
 * instead of the target address. Int members work correctly.
 * Test stores to absolute address 0100 and reads back.
 */

struct foo {
	int a;
	int b;
	char c;
	int d;
};

int main()
{
	(*(struct foo *)0100).b = 42;
	(*(struct foo *)0100).c = 7;
	(*(struct foo *)0100).d = 99;

	if ((*(struct foo *)0100).c != 7) return 1;
	if ((*(struct foo *)0100).b != 42) return 2;
	if ((*(struct foo *)0100).d != 99) return 3;
	return 0;
}
