/*
 * Store into a local char when the value comes from an int-typed
 * TEMP (a char TEMP promoted by extract_to_temp): shift results, sums,
 * and the same with a large frame (far locals).  Also the flsbuf shape
 * c1 = x >> 8.
 *
 * Found by the far-operand sweep: the "reg-mem char" ASSIGN template
 * only accepted a char-typed right side, so the store fell through to
 * the ZS byte-pointer template, which expects the address in T:X.  For
 * a B-relative char local nothing loads T:X; SBYT stored through stale
 * registers and the local kept its old value.  HEAD bfa9f06 and the
 * Jul 2026 compiler have the same fault.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

int g1, g2, g3, g4, h1, h2;

near(x, y)
int x, y;
{
	char fa, fr;

	fa = x;
	g1 = fa;
	fr = fa >> y;
	g2 = fr;
	fr = fa + y;
	g3 = fr;
	fr = x >> 8;
	g4 = fr;
	return 0;
}

far(x, y)
int x, y;
{
	int pad[180];
	char fa, fr;

	pad[0] = 1;
	fa = x;
	fr = fa << y;
	h1 = fr;
	fr = x >> 8;
	h2 = fr;
	return pad[0];
}

main()
{
	near(210, 7);
	if (g1 != 210)
		return 1;
	if (g2 != 1)
		return 2;
	if (g3 != 217)
		return 3;
	if (g4 != 0)
		return 4;
	near(01234, 3);
	if (g2 != 0234 >> 3)
		return 5;
	if (g4 != 02)
		return 6;
	if (far(0321, 1) != 1)
		return 7;
	if (h1 != 0242)
		return 8;
	far(0x5a3c, 0);
	if (h2 != 0x5a)
		return 9;
	return 0;
}
