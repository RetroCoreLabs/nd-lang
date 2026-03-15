/* Regression test for grep COLORMAP fix:
 * Dual char pointer deref in if condition.
 * Pattern from grep compile(): if(ep[c] & bittab[c])
 * reduced to pointer form to test CLASSB pressure.
 * Tests L6 classb_reduce: AND/OR with SCONV(UMUL(char))
 * on both sides needing 2 CLASSB pairs simultaneously.
 */

check_bit(ep, bt, idx)
char *ep;
char *bt;
int idx;
{
	if (ep[idx] & bt[idx])
		return 1;
	return 0;
}

main()
{
	char expbuf[8];
	char bittab[8];

	expbuf[0] = 0;
	expbuf[1] = 0;
	expbuf[3] = 8;
	bittab[0] = 1;
	bittab[1] = 2;
	bittab[3] = 8;

	if (check_bit(expbuf, bittab, 0) != 0) return 1;
	if (check_bit(expbuf, bittab, 3) != 1) return 2;

	expbuf[0] = 7;
	if (check_bit(expbuf, bittab, 0) != 1) return 3;
	if (check_bit(expbuf, bittab, 1) != 0) return 4;

	return 0;
}
