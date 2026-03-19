/* Bug 028 variant: daddr_t (long) array element to int.
 * Tests the bmap pattern where indirect block numbers are
 * read from a long array and truncated to int for block I/O.
 */
long blknos[4];

read_block(bn) int bn; { return bn + 1; }

main()
{
	int result;
	long nb;

	blknos[0] = 42;
	blknos[1] = 100;
	blknos[2] = 500;

	nb = blknos[1];
	result = (int)nb;
	if (result != 100) return 1;

	result = read_block((int)blknos[0]);
	if (result != 43) return 2;

	result = (int)blknos[2];
	if (result != 500) return 3;

	return 0;
}
