/*
 * Bug #124: long DIV/MOD with a negated divisor negated the wrong operand.
 *
 * The long UMINUS template hardcoded the AD register pair (sd/dd, sa/da)
 * instead of using register substitution (sUL/dUL, sAL/dAL) like every other
 * long template. When the UMINUS operand was placed in the TX pair -- e.g. as
 * the divisor of a long MOD/DIV (NRIGHT(RegTX)) -- the negate still operated
 * on AD, clobbering the dividend and leaving the divisor un-negated. The
 * effect was that `a % -b` computed `(-a) % b` (wrong sign for modulo) and
 * `a / -b` was correct only by the division identity.
 *
 * Fix: the long UMINUS template uses sUL/dUL + sAL/dAL so the negate operates
 * on whichever register pair (AD or TX) actually holds the operand. With the
 * fix the divisor in TX is negated (radd ... sx dx / radd ... st dt) and the
 * dividend in AD (loaded via ldd) is left intact.
 *
 * C semantics: the remainder takes the sign of the dividend, so a % -b == a % b.
 *
 * Run-level test (exercises the corrected in-tree __ldiv/__lrem helper).
 */

long
modneg(a, b)
	long a;
	long b;
{
	return a % -b;
}

long
divneg(a, b)
	long a;
	long b;
{
	return a / -b;
}

int
main()
{
	/* 100000 % -86400 == +13600 (sign of dividend) */
	if (modneg(100000L, 86400L) != 13600L)
		return 1;
	/* -100000 % 86400 == -13600 */
	if (modneg(0L - 100000L, 0L - 86400L) != 0L - 13600L)
		return 2;
	/* 100000 / -86400 == -1 */
	if (divneg(100000L, 86400L) != 0L - 1L)
		return 3;
	/* divneg(-100000,-86400) = -100000 / -(-86400) = -100000 / 86400 == -1 */
	if (divneg(0L - 100000L, 0L - 86400L) != 0L - 1L)
		return 4;
	/* small values: 7 % -3 == +1, 7 / -3 == -2 (trunc toward zero) */
	if (modneg(7L, 3L) != 1L)
		return 5;
	if (divneg(7L, 3L) != 0L - 2L)
		return 6;
	return 0;
}
