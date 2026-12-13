/*
 * A char value that pass 2 has to spill to the stack under register
 * pressure: ((uc | -1L) - (char)sc) ^ ((signed char)i & (u * uc2)).
 *
 * storemod() made the spill slot UMUL(PLUS(B, off)) typed pointer to
 * char, i.e. a 2-word char pointer here, so the store matched the SBYT
 * template, which expects the address in T:X, and the value was written
 * through stale registers (and reloaded with LBYT the same way).  The
 * nd100 storemod() (arch/nd100/local2.c, MYSTOREMOD) now makes the slot
 * an OREG.  HEAD bfa9f06 and the Jul 2026 compiler stop with a compiler
 * error on this expression.
 *
 * Returns 0 on success, else the number of the first failing check.
 */

int gi0;
signed char gsc1;
unsigned gu1;
char guc1, luc;
long gl, r;

main()
{
	gi0 = 3;
	gsc1 = -22;
	gu1 = 7;
	guc1 = 156;
	luc = 100;
	gl = -235L;
	r = gl ^ (((signed char)gi0) & (gu1 * luc));
	if (r != -235L)
		return 1;
	r = ((guc1 | -1L) - ((char)gsc1)) ^ (gu1 * luc);
	if (r != (-235L ^ 700L))
		return 2;
	r = ((guc1 | -1L) - ((char)gsc1)) ^ (((signed char)gi0) & (gu1 * luc));
	if (r != -235L)
		return 3;
	return 0;
}
