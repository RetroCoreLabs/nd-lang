/*
 * Compound assignment to a char (global, byte packed, and local) with a
 * long or unsigned long right operand: c ^= l, c |= l, c += l, c -= ul.
 *
 * The global char store (Zc, arch/nd100/local2.c) saved the value with
 * a hardcoded "copy sa dd"; after the long-to-char mask the value was in
 * T and A held the 0377 mask, so 0377 was stored.  Wrong in HEAD bfa9f06
 * and the Jul 2026 compiler.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

char gc, gd;
signed char gs;
long gl;
unsigned long gul;
int gi;

main()
{
	char lc;

	gc = 5;
	gd = 9;
	gl = 2L;
	gc ^= gl;
	if (gc != 7)
		return 1;
	if (gd != 9)
		return 2;
	gc = 5;
	gc |= gl;
	if (gc != 7)
		return 3;
	gc = 5;
	gc += gl;
	if (gc != 7)
		return 4;
	gc = 5;
	gi = 2;
	gc += gi;
	if (gc != 7)
		return 5;
	lc = 5;
	lc ^= gl;
	if (lc != 7)
		return 6;
	gs = -3;
	gs &= gl;
	if (gs != 0)
		return 7;
	gc = 200;
	gul = 3L;
	gc -= gul;
	if (gc != 197)
		return 8;
	return 0;
}
