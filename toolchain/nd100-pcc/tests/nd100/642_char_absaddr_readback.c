/* Read char member at absolute address into local, use in arithmetic. */

struct regs {
	int status;
	char flags;
	int data;
};

int main()
{
	unsigned f;

	(*(struct regs *)0100).status = 10;
	(*(struct regs *)0100).flags = 3;
	(*(struct regs *)0100).data = 20;

	f = (*(struct regs *)0100).flags;
	if (f != 3) return 1;

	f = f + (*(struct regs *)0100).status;
	if (f != 13) return 2;

	f = (*(struct regs *)0100).data - (*(struct regs *)0100).flags;
	if (f != 17) return 3;

	return 0;
}
