/* Test: frame exactly at 128 words - 1 word over HW limit */
/* ND-100 B-relative addressing is 8-bit signed: max offset 127 */
/* This tests the boundary: 126 words of locals + 2 overhead = 128 */

int
main()
{
	char buf[252];
	int i;

	buf[0] = 'A';
	buf[251] = 'Z';
	i = buf[0] + buf[251];
	if (i != ('A' + 'Z'))
		return 1;
	return 0;
}
