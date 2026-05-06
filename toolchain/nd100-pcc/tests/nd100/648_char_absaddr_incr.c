/* Increment/decrement char member at absolute address.
 * Tests read-modify-write cycle through the folded path.
 */

struct counter {
	int id;
	char count;
	int limit;
};

int main()
{
	(*(struct counter *)0100).count = 0;
	(*(struct counter *)0100).limit = 5;

	/* increment in a loop */
	while ((*(struct counter *)0100).count <
	       (*(struct counter *)0100).limit) {
		(*(struct counter *)0100).count =
		    (*(struct counter *)0100).count + 1;
	}

	if ((*(struct counter *)0100).count != 5) return 1;

	/* decrement */
	(*(struct counter *)0100).count =
	    (*(struct counter *)0100).count - 2;
	if ((*(struct counter *)0100).count != 3) return 2;

	return 0;
}
