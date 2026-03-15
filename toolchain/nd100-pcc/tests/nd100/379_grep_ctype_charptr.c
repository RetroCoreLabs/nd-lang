/* Regression test for grep COLORMAP fix:
 * ctype-style array indexed by char pointer dereference.
 * Pattern: table[*p] & mask (from grep yflag block)
 * Tests classb_reduce: char array indexed by deref
 * of a register char pointer.
 */

is_lower(tbl, s, mask)
char *tbl;
char *s;
int mask;
{
	register char *p;
	int v;

	p = s;
	v = tbl[*p];
	if (v & mask)
		return 1;
	return 0;
}

main()
{
	char tbl[128];
	char buf[4];
	int i;

	for (i = 0; i < 128; i++)
		tbl[i] = 0;
	tbl['a'] = 02;
	tbl['b'] = 02;
	tbl['A'] = 01;
	tbl['1'] = 04;

	buf[0] = 'a';
	buf[1] = 0;
	if (is_lower(tbl, buf, 02) != 1) return 1;

	buf[0] = 'A';
	if (is_lower(tbl, buf, 02) != 0) return 2;

	buf[0] = 'A';
	if (is_lower(tbl, buf, 01) != 1) return 3;

	buf[0] = '1';
	if (is_lower(tbl, buf, 02) != 0) return 4;

	return 0;
}
