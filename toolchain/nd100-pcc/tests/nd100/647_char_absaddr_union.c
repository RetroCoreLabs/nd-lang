/* Char member in union at absolute address. */

struct outer {
	int tag;
	union {
		int ival;
		char cval;
	} u;
	int next;
};

int main()
{
	(*(struct outer *)0100).tag = 1;
	(*(struct outer *)0100).u.cval = 77;
	(*(struct outer *)0100).next = 99;

	if ((*(struct outer *)0100).u.cval != 77) return 1;
	if ((*(struct outer *)0100).next != 99) return 2;

	/* write int to union, read back as int */
	(*(struct outer *)0100).u.ival = 200;
	if ((*(struct outer *)0100).u.ival != 200) return 3;

	return 0;
}
