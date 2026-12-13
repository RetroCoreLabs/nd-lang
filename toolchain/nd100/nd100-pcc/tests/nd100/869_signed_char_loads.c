/*
 * Explicit signed char (the tree is compiled with -xuchar, so plain
 * char is unsigned) loaded every way: global scalar, global array with
 * constant and variable index, through a pointer, struct member (global
 * and through a pointer), local, argument, return value, compare < 0.
 *
 * Found while clearing open items: the signed char dereference
 * template emitted "bskp zro 070 t" (not assemblable) and sign-extended
 * the wrong register; the global char load (ZT) zero-extended signed
 * char (sha zin / plain lbyt).
 *
 * Returns 0 on success, else the number of the first failing check.
 */

signed char gc;
signed char ga[6];
struct sc {
	signed char a, b;
	int n;
	signed char c;
} gs, *gp;
int g;

sret(p)
signed char *p;
{
	return (*p);
}

signed char
pass(c)
signed char c;
{
	return (c);
}

main()
{
	signed char lc, *p;
	int i;

	gc = -3;
	ga[0] = -1; ga[1] = 127; ga[2] = -128; ga[3] = 5; ga[4] = -100;
	if (gc != -3)
		return 1;
	g = gc;
	if (g != -3)
		return 2;
	if (ga[0] != -1 || ga[2] != -128 || ga[1] != 127)
		return 3;
	i = 4;
	if (ga[i] != -100)
		return 4;
	i = 2;
	if (ga[i] >= 0)
		return 5;
	p = ga + 2;
	if (*p != -128 || sret(ga + 4) != -100 || sret(ga + 3) != 5)
		return 6;
	gs.a = -7; gs.b = 9; gs.c = -60;
	gp = &gs;
	if (gs.a != -7 || gs.c != -60 || gp->a != -7 || gp->c != -60)
		return 7;
	if (gp->b != 9)
		return 8;
	lc = ga[4];
	if (lc != -100)
		return 9;
	lc = gp->c;
	g = lc;
	if (g != -60)
		return 10;
	if (pass(-42) != -42 || pass(ga[0]) != -1)
		return 11;
	if (gc < 0 && ga[3] < 0)
		return 12;
	return 0;
}
