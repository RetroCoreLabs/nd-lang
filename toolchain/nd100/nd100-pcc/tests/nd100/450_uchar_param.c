/* Bug 029: unsigned char parameter treated as 0 words.
 * PCC gives unsigned char params 0 width, so the next
 * parameter overwrites the same stack slot.
 */

int test_uchar(c, val)
	unsigned char c;
	int val;
{
	if (c != 65) return 1;
	if (val != 42) return 2;
	return 0;
}

main()
{
	return test_uchar(65, 42);
}
