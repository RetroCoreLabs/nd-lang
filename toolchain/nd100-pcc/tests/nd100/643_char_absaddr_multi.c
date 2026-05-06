/* Multiple char members in struct at absolute address. */

struct multi {
	char a;
	char b;
	char c;
	int x;
};

int main()
{
	(*(struct multi *)0100).a = 11;
	(*(struct multi *)0100).b = 22;
	(*(struct multi *)0100).c = 33;
	(*(struct multi *)0100).x = 44;

	if ((*(struct multi *)0100).a != 11) return 1;
	if ((*(struct multi *)0100).b != 22) return 2;
	if ((*(struct multi *)0100).c != 33) return 3;
	if ((*(struct multi *)0100).x != 44) return 4;

	/* cross-member arithmetic */
	if ((*(struct multi *)0100).a + (*(struct multi *)0100).b +
	    (*(struct multi *)0100).c != 66) return 5;

	return 0;
}
