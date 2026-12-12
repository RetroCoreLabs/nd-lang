/* Regression test for grep COLORMAP fix:
 * Compound assignment with shift+mask char array indexing.
 * Pattern from grep.c compile(): ep[c>>3] |= bittab[c&07]
 * Tests classb_reduce UMUL handler: extracts shift index
 * to TEMP before OREQ decomposition creates 2 CLASSB pairs.
 * Uses local arrays to avoid separate global char |= bug.
 */

set_bits(ep, bt, c)
char *ep;
char *bt;
int c;
{
	ep[c>>3] |= bt[c&07];
}

main()
{
	char expbuf[32];
	char bittab[8];
	int i;

	for (i = 0; i < 32; i++)
		expbuf[i] = 0;
	bittab[0] = 1;
	bittab[1] = 2;
	bittab[2] = 4;
	bittab[3] = 8;
	bittab[4] = 16;
	bittab[5] = 32;
	bittab[6] = 64;
	bittab[7] = 0;

	set_bits(expbuf, bittab, 0);
	if (expbuf[0] != 1) return 1;

	set_bits(expbuf, bittab, 3);
	if (expbuf[0] != 9) return 2;

	set_bits(expbuf, bittab, 5);
	if (expbuf[0] != 41) return 3;

	set_bits(expbuf, bittab, 8);
	if (expbuf[1] != 1) return 4;

	return 0;
}
