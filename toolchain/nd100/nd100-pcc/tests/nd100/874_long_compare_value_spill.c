/*
 * A long compare used as a value whose operand has to be spilled:
 * r = (lul > (gl0 >> 23)).
 *
 * shorttemp() (mip/regs.c) spilled the PARENT of an addressable node,
 * here the compare itself, which left CBRANCH(U*) and "Cannot generate
 * code, op U*".  It now stores the compare's other operand.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

long gl0;
unsigned long lul;

main()
{
	long r;

	gl0 = 0x40000000L;
	lul = 100L;
	r = (lul > (gl0 >> 23));
	if (r != 0L)
		return 1;
	lul = 200L;
	r = (lul > (gl0 >> 23));
	if (r != 1L)
		return 2;
	gl0 = -8L;
	r = (gl0 > (gl0 >> 1));
	if (r != 0L)
		return 3;
	return 0;
}
