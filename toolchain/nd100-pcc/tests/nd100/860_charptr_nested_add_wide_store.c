/*
 * Store a value wider than char through *(q + X + 1), where X needs
 * work of its own: -i, a char variable, (int) of a long.  The tree is
 * UMUL(PLUS(PLUS(q, X), 1)), so the index sits in the inner char *
 * PLUS.  Also += on such an element.
 *
 * Found by the char-access edge sweep while fixing BSD port bugs
 * #106/#107.  Before the fix each store below stopped ccom with
 * "cannot color graph - COLORMAP() bug?".
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char gb[16];
char *gcp;

st_neg(i, v)
int i, v;
{
	*(gcp + -i + 8) = v;
}

st_chr(cc, v)
char cc;
int v;
{
	*(gcp + cc + 1) = v;
}

st_lng(lx, v)
long lx;
short v;
{
	*(gcp + (int)lx + 1) = v;
}

pl_neg(i)
int i;
{
	*(gcp + -i + 8) += 2;
}

main()
{
	int k;

	for (k = 0; k < 16; k++)
		gb[k] = 'a' + k;
	gcp = gb;

	st_neg(3, 'Q');
	if (gb[5] != 'Q' || gb[4] != 'e' || gb[6] != 'g')
		return 1;
	st_chr(6, 'R');
	if (gb[7] != 'R' || gb[6] != 'g' || gb[8] != 'i')
		return 2;
	st_lng(9L, 'S');
	if (gb[10] != 'S' || gb[9] != 'j' || gb[11] != 'l')
		return 3;
	pl_neg(8);
	if (gb[0] != 'a' + 2 || gb[1] != 'b')
		return 4;
	gcp = &gb[1];
	st_neg(2, 'T');
	if (gb[7] != 'T' || gb[6] != 'g' || gb[8] != 'i')
		return 5;
	return 0;
}
