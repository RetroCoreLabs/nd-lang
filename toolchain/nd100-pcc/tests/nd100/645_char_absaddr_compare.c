/* Comparisons involving char member at absolute address. */

struct ctl {
	int mode;
	char err;
	int count;
};

int main()
{
	(*(struct ctl *)0100).err = 0;
	(*(struct ctl *)0100).mode = 5;

	/* compare against zero */
	if ((*(struct ctl *)0100).err != 0) return 1;

	(*(struct ctl *)0100).err = 42;

	/* compare against constant */
	if ((*(struct ctl *)0100).err != 42) return 2;

	/* compare against other member */
	(*(struct ctl *)0100).count = 42;
	if ((*(struct ctl *)0100).err != (*(struct ctl *)0100).count)
		return 3;

	/* less-than / greater-than */
	(*(struct ctl *)0100).err = 10;
	if ((*(struct ctl *)0100).err >= (*(struct ctl *)0100).count)
		return 4;

	return 0;
}
